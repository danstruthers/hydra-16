; ****************************************************************************
; cast.s - (dq0p) view.c's look about worked out in its grid (the hub's LOOK_BANK, in the window): the squares round
; the character, a row of 64 to 128 bytes, each two (its flags, G_*, and its floor's height), the view's squares
; (2 g_r + 1 each way) in the middle, the eyes in theirs, and g_m more each way for the lamps' lines (a lit thing
; lying about lights the squares within its reach that it has a clear line to: things.c's lamps).  Each square of a
; row of the view's that can be seen (not rock, within the range, not behind, lit: within the light's reach, a
; room's light, a lamp's) is seen if a line from the eyes reaches it with nothing in the way (no wall or rock, no
; shut door nor closed shutters, no floor above the line): Bresenham's line and its heights (ez + (tz - ez) * k / n)
; as view.c's clear () had them, worked out a step at a time without dividing: the eye's line of ../dq0w/line.inc
; (every other line the game draws, the denizens' sight, a missile's, a smell's), the same squares, heights and rule
; (its doors and windows by line.inc's ln_portal: rdoors), worked out in the grid; seen, it's marked (G_VIS,
; G_SEEN), and the walls, doors and windows round it too if it's a room's floor (G_INSIDE), those in the view.  (In
; C, the squares reached through at () thousands of times, a look took some 1.6 s of the senses' CPU.)  A look one
; way's range (view.c's v_way: twice a glance's, 31 squares at most) reaches only the quarter ahead (within 45
; degrees of the way the character faces) past a glance's (g_o2, its square: g_r2, a glance's own).
;
;   void __fastcall__ cast_row (unsigned char j);   the view's row j (0 to 2 g_r)
;   void cast_own (void);                           the character's own square: seen if anything lights it (else
;                                                   ;   remembered), the walls round it
;   void __fastcall__ cast_lamp (unsigned char w);  the light layer's (light.c): a lamp's squares, w each way round
;                                                   ;   it (the lamp g_li[0], g_lj[0], its reach g_lr[0]), each it
;                                                   ;   lights marked G_LAMP (its own, or a clear line to it)
;   void __fastcall__ spans (unsigned char g);      a look one way's: each row's squares that may be seen (s_lo,
;                                                   ;   s_hi: cast_row looks at those alone, v_span) and the grid's
;                                                   ;   (blo, bhi: rect makes those alone), farlook's, 2026-12-17
;
; Each square cast_row and cast_own mark, the row's marks reach it: g_lo[j] and g_hi[j], the first and the last
; column of row j marked (the view's; g_lo 0xFF, none: view.c sets them so first), so that view.c marks the chunks'
; squares only there.
;
; And the grid made (rect, below), the chunks' runs of squares in and out of it (run_in, run_out, light_in), and the
; light layer's lamps' lines kept (lc_find, lc_apply, at the end).  All of it is the paged ROM's (the senses' module,
; dq0prom: ROMCODE, called by jsr, no copy), part look's before, copied in once a look (farlook's, 2026-12-17).

            .macpack    longbranch
            .export     _cast_row, _cast_own, _cast_lamp, _eye_edge, _spans
            .export     _g_r, _g_m, _g_r2, _g_l2, _g_u2, _g_hx, _g_hy, _g_ez, _g_bright, _g_lmax, _g_o2
            .export     _g_nl, _g_li, _g_lj, _g_lr, _g_lzl, _g_lzh, _g_lo, _g_hi, _v_span, _s_lo, _s_hi
            .importzp   ptr1, ptr2

G_OPAQUE    = $01                           ; (view.c's: the eye doesn't see past it,
G_SKIP      = $02                           ;   nothing to see on it (rock, or no square),
G_LIT       = $04                           ;   a room's light reaches it,
G_INSIDE    = $08                           ;   a room's floor,
G_WALL      = $10                           ;   a wall, a door, a window,
G_LAMP      = $20                           ;   lit by the lamp (cast_lamp's),
G_VIS       = $40                           ;   seen now, seen: the chunks' T_VIS, T_SEEN)
G_SEEN      = $80

            .bss
_g_r:       .res        1                   ; The range
_g_m:       .res        1                   ; The lamps' squares more, each way
_g_r2:      .res        2                   ; The range's square, the light's (night vision's already),
_g_l2:      .res        2                   ;   ultravision's
_g_u2:      .res        2
_g_o2:      .res        2                   ; A glance's range's square (a look one way's further, the quarter ahead)
_g_hx:      .res        1                   ; The way the character faces (-1, 0, 1 each way)
_g_hy:      .res        1
_g_ez:      .res        2                   ; The eyes' height (its floor's and five feet)
_g_bright:  .res        1                   ; Its own light, or ultravision (its own square seen)
_g_lmax:    .res        1                   ; The greater of their reaches, in squares
_g_nl:      .res        1                   ; The lamps: how many, each one's square in the grid, its reach, the
_g_li:      .res        4                   ;   light's height (its floor's and two feet)
_g_lj:      .res        4
_g_lr:      .res        4
_g_lzl:     .res        4
_g_lzh:     .res        4
_g_lo:      .res        63                  ; Each row's marks: the first column, the last (the view's 2 g_r + 1 at
_g_hi:      .res        63                  ;   most, 63: a look one way's)
_v_span:    .res        1                   ; A look one way's (view.c's spans, farlook's): each row's squares that may
_s_lo:      .res        63                  ;   be seen alone looked at, s_lo to s_hi (none: s_lo past s_hi), and the
_s_hi:      .res        63                  ;   grid made only at blo to bhi (rect's); 0, every square
zl:         .res        1                   ; (cast_row's: the columns left of the light's reach under zl, right of it
zr:         .res        1                   ;   from zr, grid columns; the row's end, iendm; the bytes of a run, ylim)
iendm:      .res        1
ylim:       .res        1
sg:         .res        1                   ; (spans's: a glance's reach; the row's distance from the eyes' row, sk,
sk:         .res        1                   ;   the range's half-width there, scw, a glance's, sgw ($FF none); the row,
scw:        .res        1                   ;   spj, how far ahead it is, sfy; its span made, hlo to hhi, of each
sgw:        .res        1                   ;   reach's, ta to tb; the view's last column, se)
spj:        .res        1
sfy:        .res        1
hlo:        .res        1
hhi:        .res        1
ta:         .res        1
tb:         .res        1
se:         .res        1
rj:         .res        1                   ; (The square: its row and column in the grid,
ri:         .res        1
dy:         .res        1                   ;   from the eyes, each way,
dx:         .res        1
ady:        .res        1                   ;   how far (its square: sqy, d2),
adx:        .res        1
sqy:        .res        2
d2:         .res        2
fy:         .res        1                   ;   ahead (the row's part: behind if less than 0))
ilo:        .res        1                   ; (cast_row's columns that may be seen: the view's, ilo to ihi,
ihi:        .res        1                   ;   iend after them; e, fy as a square next to the eyes is seen
iend:       .res        1                   ;   behind)
ef:         .res        1
spx:        .res        1                   ; (cast_row's: a look one way's row's span's farthest column from the eyes')
lmx:        .res        1                   ; (cast_row's: |dx| under it lit by the light carried or ultravision,
lq:         .res        2                   ;   the greater of their squares lq; 0, none)
wlim:       .res        1                   ; (The view's squares each way: 2 g_r + 1)
eye:        .res        2                   ; (The eyes' square in the grid)
reye:       .res        2                   ; (A line's: from its square, its height, to the square at ptr2
rez:        .res        2                   ;   (rdx, rdy; how far, radx, rady),
rdx:        .res        1
rdy:        .res        1
radx:       .res        1
rady:       .res        1
e:          .res        1                   ;   Bresenham's error,
e2:         .res        1
n:          .res        1                   ;   its steps,
sxl:        .res        1                   ;   a step along and across, in the grid,
sxh:        .res        1
syl:        .res        1
syh:        .res        1
ad:         .res        2                   ;   the rise or fall to the square's floor,
neg:        .res        1
acc:        .res        2                   ;   what's left of it over the steps so far,
line:       .res        2                   ;   and the line's height there
el:         .res        2                   ;   (a square's floor, 16 bits))
lk:         .res        1                   ; (A lamp)
qf:         .res        1                   ; (quarter's: how far ahead, how far across)
qc:         .res        1

            .rodata
sq:         .word       0, 1, 4, 9, 16, 25, 36, 49, 64, 81, 100, 121, 144, 169, 196, 225, 256, 289, 324, 361
            .word       400, 441, 484, 529, 576, 625, 676, 729, 784, 841, 900, 961
wdx:        .byte       $FF, 0, 1, $FF, 1, $FF, 0, 1            ; (The eight round a square)
wdy:        .byte       $FF, $FF, $FF, 0, 0, 1, 1, 1
wol:        .byte       <-130, <-128, <-126, <-2, <2, <126, <128, <130
woh:        .byte       >-130, >-128, >-126, >-2, >2, >126, >128, >130
wall:       .byte       G_WALL

            .segment    "ROMCODE"
; The grid's square (column .X, row .A) in .A (low) and .Y (high): $8000 + row * 128 + column * 2
square:
            lsr         a
            ora         #$80
            tay
            lda         #0
            ror         a
            sta         el
            txa
            asl         a
            ora         el
            rts

; The eyes' square, and the view's size
setup:
            lda         _g_r
            asl         a
            clc
            adc         #1
            sta         wlim
            lda         _g_r
            clc
            adc         _g_m
            tax
            jsr         square
            sta         eye
            sty         eye + 1
            rts

_cast_own:
            jsr         setup
            lda         _g_r
            clc
            adc         _g_m
            sta         ri
            sta         rj
            lda         eye
            sta         ptr2
            lda         eye + 1
            sta         ptr2 + 1
            ldy         #0
            lda         (ptr2),y
            and         #G_LIT              ; Lit: by a room's light, its own, ultravision, a lamp
            ora         _g_bright
            bne         @lit
            jsr         lamps
            bcs         @lit
            ldy         #0
            lda         (ptr2),y
            ora         #G_SEEN
            sta         (ptr2),y
            jmp         noted
@lit:       ldy         #0
            lda         (ptr2),y
            ora         #G_VIS | G_SEEN
            sta         (ptr2),y
            jsr         noted
            ldy         #0
            lda         (ptr2),y
            and         #G_INSIDE
            beq         @done
            jmp         walls
@done:      rts

; cast_lamp (w): w in .A
_cast_lamp:
            sta         wlim
            lda         #0
            sta         rj
@row:       lda         #0
            sta         ri
@sq:        ldx         ri
            lda         rj
            jsr         square
            sta         ptr2
            sty         ptr2 + 1
            ldy         #0
            lda         (ptr2),y
            and         #G_SKIP
            bne         @next
            jsr         lamps
            bcc         @next
            ldy         #0
            lda         (ptr2),y
            ora         #G_LAMP
            sta         (ptr2),y
@next:      inc         ri
            lda         ri
            cmp         wlim
            bcc         @sq
            inc         rj
            lda         rj
            cmp         wlim
            bcc         @row
            rts

; cast_row (j): j in .A
_cast_row:
            pha
            jsr         setup
            pla
            sec                                 ; The row's part: from the eyes, its square, ahead
            sbc         _g_r
            sta         dy
            bpl         @dy
            eor         #$FF
            clc
            adc         #1
@dy:        sta         ady
            asl         a
            tax
            lda         sq,x
            sta         sqy
            lda         sq + 1,x
            sta         sqy + 1
            lda         _g_hy
            beq         @fy
            bmi         @fyn
            lda         dy
            jmp         @fy
@fyn:       lda         #0
            sec
            sbc         dy
@fy:        sta         fy
            lda         _v_span             ; (A look one way's: none of the row's squares may be seen, none; the
            beq         @dmr                ;   range's columns looked for from its span's farthest from the eyes,
            lda         dy                  ;   spx, not the range's: farlook's, 2026-12-17)
            clc
            adc         _g_r
            tax
            lda         _s_hi,x
            cmp         _s_lo,x
            bcs         @sp
            rts
@sp:        sec
            sbc         _g_r
            bpl         @s1
            lda         #0
@s1:        sta         spx
            lda         _g_r
            sec
            sbc         _s_lo,x
            bmi         @s2
            cmp         spx
            bcc         @s2
            sta         spx
@s2:        ldx         spx
            bra         @dm
@dmr:       ldx         _g_r                ; The columns that may be seen: in range (|dx| at most dxm, sq[dxm] +
@dm:        txa                             ;   sqy within r2),
            asl         a
            tay
            lda         sq,y
            clc
            adc         sqy
            sta         d2
            lda         sq + 1,y
            adc         sqy + 1
            sta         d2 + 1
            lda         _g_r2
            cmp         d2
            lda         _g_r2 + 1
            sbc         d2 + 1
            bcs         @dmok
            dex
            bpl         @dm
            rts                             ; (None)
@dmok:      stx         adx
            lda         _g_l2               ; (The columns the light carried or ultravision reaches: lmx)
            ldy         _g_l2 + 1
            cmp         _g_u2
            tya
            sbc         _g_u2 + 1
            bcs         @lq
            lda         _g_u2
            ldy         _g_u2 + 1
            jmp         @lqs
@lq:        lda         _g_l2
@lqs:       sta         lq
            sty         lq + 1
            cmp         sqy                 ;   (none if the row's past it: lmx 0)
            tya
            sbc         sqy + 1
            bcs         @lmgo
            ldx         #$FF
            bra         @lmok
@lmgo:      ldx         adx                 ;   (from the light's reach, or the range's if it's less)
            cpx         _g_lmax
            bcc         @lm
            ldx         _g_lmax
@lm:        txa
            asl         a
            tay
            lda         sq,y
            clc
            adc         sqy
            sta         d2
            lda         sq + 1,y
            adc         sqy + 1
            sta         d2 + 1
            lda         lq
            cmp         d2
            lda         lq + 1
            sbc         d2 + 1
            bcs         @lmok
            dex
            bpl         @lm
@lmok:      inx
            stx         lmx
            lda         _g_r
            sec
            sbc         adx
            sta         ilo
            lda         _g_r
            clc
            adc         adx
            sta         ihi
            lda         fy                  ;   and not behind (hx dx + fy at least 0), but next to the eyes
            ldx         ady                 ;   (|dx|, |dy| 1 at most): ef, fy or (next to them) 1 if more
            cpx         #2
            bcs         @ef
            cmp         #1
            bpl         @ef
            lda         #1
@ef:        sta         ef
            lda         _g_hx
            beq         @hx0
            bmi         @hxn
            lda         _g_r                ; (hx 1: dx at least -ef)
            sec
            sbc         ef
            bmi         @in
            cmp         ilo
            bcc         @in
            sta         ilo
            jmp         @in
@hxn:       lda         _g_r                ; (hx -1: dx at most ef)
            clc
            adc         ef
            jmi         @none
            cmp         ihi
            bcs         @in
            sta         ihi
            jmp         @in
@hx0:       lda         fy                  ; (hx 0: all if fy at least 0, else those next to the eyes)
            bpl         @in
            lda         ady
            cmp         #2
            jcs         @none
            lda         _g_r
            sec
            sbc         #1
            cmp         ilo
            bcc         @hx1
            sta         ilo
@hx1:       lda         _g_r
            clc
            adc         #1
            cmp         ihi
            bcs         @in
            sta         ihi
@in:        lda         _v_span             ;   and (a look one way's) the row's squares that may be seen
            beq         @in2
            lda         dy
            clc
            adc         _g_r
            tax
            lda         _s_lo,x
            cmp         ilo
            bcc         @sl
            sta         ilo
@sl:        lda         _s_hi,x
            cmp         ihi
            bcs         @in2
            sta         ihi
@in2:       lda         ihi
            cmp         ilo
            bcc         @none
            clc
            adc         #1
            sta         iend
            clc                                 ; (Past the light carried and ultravision, its columns in the
            adc         _g_m                    ;   grid's: those left of zl and from zr on, the row's to iendm)
            sta         iendm
            lda         _g_m
            clc
            adc         _g_r
            tax
            sec
            sbc         lmx
            clc
            adc         #1
            sta         zl
            txa
            clc
            adc         lmx
            sta         zr
            lda         dy                  ; Its first square
            clc
            adc         _g_r
            clc
            adc         _g_m
            sta         rj
            lda         ilo
            clc
            adc         _g_m
            sta         ri
            tax
            lda         rj
            jsr         square
            sta         ptr2
            sty         ptr2 + 1
            jmp         @sq
@none:      rts
@sq:        lda         _g_nl               ; Each square (no lamps, past the light carried and ultravision: a run
            bne         @slow               ;   of them passed over at a time to one a room's light lights, the
            lda         ri                  ;   rest of them not lit; farlook's, 2026-12-17)
            cmp         zl
            bcc         @fast
            cmp         zr
            bcc         @slow
            lda         iendm               ; (Right of the light's reach: to the row's end)
            bra         @fz
@fast:      lda         zl                  ; (Left of it: to zl, or the row's end)
            cmp         iendm
            bcc         @fz
            lda         iendm
@fz:        sec
            sbc         ri
            asl         a
            sta         ylim
            ldy         #0
@f1:        lda         (ptr2),y
            and         #G_SKIP | G_LIT
            cmp         #G_LIT
            beq         @fhit
            iny
            iny
            cpy         ylim
            bcc         @f1
@fhit:      tya                             ; (ptr2 and ri on past those passed over)
            clc
            adc         ptr2
            sta         ptr2
            bcc         @fc
            inc         ptr2 + 1
@fc:        tya
            lsr         a
            clc
            adc         ri
            sta         ri
            cpy         ylim
            bcc         @full               ; (A room's light's square: looked at)
            sec                             ; (None: on, or the row's end)
            sbc         _g_m
            cmp         iend
            jcc         @sq
            rts
@slow:      ldy         #0                  ;   something to see,
            lda         (ptr2),y
            tax
            and         #G_SKIP
            jne         @next
            lda         _g_nl               ;   (quickly: not a room's light, no lamps, beyond the light
            bne         @full               ;   carried and ultravision, it's not lit)
            txa
            and         #G_LIT
            bne         @full
            lda         ri
            sec
            sbc         _g_m
            sec
            sbc         _g_r
            bpl         @qx
            eor         #$FF
            clc
            adc         #1
@qx:        cmp         lmx
            jcs         @next
@full:      lda         ri
            sec
            sbc         _g_m
            sec
            sbc         _g_r
            sta         dx
            bpl         @dx
            eor         #$FF
            clc
            adc         #1
@dx:        sta         adx
            asl         a
            tax
            lda         sq,x                ;   within the range (not the eyes' own),
            clc
            adc         sqy
            sta         d2
            lda         sq + 1,x
            adc         sqy + 1
            sta         d2 + 1
            ora         d2
            jeq         @next
            lda         _g_o2               ;   (a glance's range: as quick as ever; past it, a look one way's,
            cmp         d2                  ;   in the quarter ahead),
            lda         _g_o2 + 1
            sbc         d2 + 1
            bcs         @inq
            lda         _g_r2
            cmp         d2
            lda         _g_r2 + 1
            sbc         d2 + 1
            jcc         @next
            jsr         quarter
            jcc         @next
@inq:       lda         _g_hx               ;   not behind (but beside),
            beq         @fx
            bmi         @fxn
            lda         dx
            jmp         @fx
@fxn:       lda         #0
            sec
            sbc         dx
@fx:        clc
            adc         fy
            bpl         @ahead
            lda         d2 + 1
            jne         @next
            lda         d2
            cmp         #3
            jcs         @next
@ahead:     lda         _g_l2               ;   lit (within the light's reach, ultravision's; a room's light, a
            cmp         d2                  ;   lamp's),
            lda         _g_l2 + 1
            sbc         d2 + 1
            bcs         @lit
            lda         _g_u2
            cmp         d2
            lda         _g_u2 + 1
            sbc         d2 + 1
            bcs         @lit
            ldy         #0
            lda         (ptr2),y
            and         #G_LIT
            bne         @lit
            jsr         lamps
            bcc         @next
@lit:       jsr         eyeray              ;   and a line to it from the eyes clear: seen
            bcc         @next
            ldy         #0
            lda         (ptr2),y
            ora         #G_VIS | G_SEEN
            sta         (ptr2),y
            jsr         noted
            ldy         #0
            lda         (ptr2),y
            and         #G_INSIDE
            beq         @next
            jsr         walls
@next:      lda         ptr2
            clc
            adc         #2
            sta         ptr2
            inc         ri
            lda         ri
            sec
            sbc         _g_m
            cmp         iend
            jcc         @sq
            rts

; void __fastcall__ spans (unsigned char g): a look one way's rows' spans (view.c's, farlook's, 2026-12-17), g a glance's
; reach, the view's set (g_r, g_r2, g_o2: g squared; g_hx, g_hy): s_lo[j] to s_hi[j], row j's squares that may be seen,
; the view's columns ($FF, 0: none), those of a glance's reach not behind (cast_row's hx dx + fy at least 0), those of
; the range's in the quarter ahead (its quarter: on a compass way |dx| at most fy, or |dy| at most hx dx; on a
; diagonal the quadrant ahead) and those beside the eyes; blo[j] to bhi[j], the grid's (rect's), the row's and the
; rows' beside it, a square more each way
_spans:
            sta         sg
            sta         sgw
            lda         _g_r
            sta         scw
            stz         sk
@k:         lda         sk                  ; Each distance from the eyes' row: the range's half-width (its square
            asl         a                   ;   and the row's within g_r2), a glance's (within g_o2)
            tay
@c1:        lda         scw
            asl         a
            tax
            jsr         @d2
            lda         _g_r2
            cmp         d2
            lda         _g_r2 + 1
            sbc         d2 + 1
            bcs         @c2
            dec         scw
            bra         @c1
@c2:        lda         sgw
            bmi         @c3
            asl         a
            tax
            jsr         @d2
            lda         _g_o2
            cmp         d2
            lda         _g_o2 + 1
            sbc         d2 + 1
            bcs         @c3
            dec         sgw
            bra         @c2
@c3:        lda         sk                  ; The row before the eyes' (dy -k: fy -hy k), and the one after (k)
            ldx         _g_hy
            beq         @f0
            bmi         @f1
            eor         #$FF
            inc         a
            bra         @f1
@f0:        lda         #0
@f1:        sta         sfy
            lda         _g_r
            sec
            sbc         sk
            tax
            jsr         sprow
            lda         #0
            sec
            sbc         sfy
            sta         sfy
            lda         _g_r
            clc
            adc         sk
            tax
            jsr         sprow
            inc         sk
            lda         sk
            cmp         _g_r
            beq         @k
            bcc         @k
            lda         _g_r                ; The grid's
            asl         a
            sta         se
            ldx         #0
@g:         lda         _s_lo,x
            sta         ta
            lda         _s_hi,x
            sta         tb
            txa
            beq         @g1
            lda         _s_lo - 1,x
            cmp         ta
            bcs         @g0
            sta         ta
@g0:        lda         _s_hi - 1,x
            cmp         tb
            bcc         @g1
            sta         tb
@g1:        cpx         se
            bcs         @g2
            lda         _s_lo + 1,x
            cmp         ta
            bcs         @g3
            sta         ta
@g3:        lda         _s_hi + 1,x
            cmp         tb
            bcc         @g2
            sta         tb
@g2:        lda         tb                  ; (None: $FF, 0)
            cmp         ta
            bcs         @g4
            lda         #$FF
            sta         _blo,x
            stz         _bhi,x
            bra         @gn
@g4:        lda         ta                  ; (A square more each way, in the view)
            beq         @g5
            dec         a
@g5:        sta         _blo,x
            lda         tb
            cmp         se
            bcs         @g6
            inc         a
@g6:        sta         _bhi,x
@gn:        inx
            cpx         se
            beq         @g
            bcc         @g
            rts
@d2:        lda         sq,x                ; (d2: sq[.X / 2] + sq[.Y / 2])
            clc
            adc         sq,y
            sta         d2
            lda         sq + 1,x
            adc         sq + 1,y
            sta         d2 + 1
            rts

; (Row .X's span (spans's): sk its distance from the eyes' row, sfy how far ahead it is, scw and sgw the reaches'
; half-widths there)
sprow:
            stx         spj
            lda         #$FF
            sta         hlo
            stz         hhi
            lda         sgw                 ; A glance's reach, not behind
            bmi         @q
            lda         _g_r
            sec
            sbc         sgw
            sta         ta
            lda         _g_r
            clc
            adc         sgw
            sta         tb
            lda         _g_hx
            beq         @g0
            bmi         @gw
            lda         _g_r                ; (hx 1: dx at least -fy)
            sec
            sbc         sfy
            cmp         ta
            bcc         @ga
            sta         ta
            bra         @ga
@gw:        lda         _g_r                ; (hx -1: dx at most fy)
            clc
            adc         sfy
            cmp         tb
            bcs         @ga
            sta         tb
            bra         @ga
@g0:        lda         sfy                 ; (hx 0: fy at least 0)
            bmi         @q
@ga:        jsr         hull
@q:         lda         _g_hx               ; The range's, the quarter ahead
            bne         @qx
            lda         sfy                 ; (North or south: |dx| at most fy)
            jmi         @a
            cmp         scw
            bcc         @qm
            lda         scw
@qm:        sta         tb
            lda         _g_r
            sec
            sbc         tb
            sta         ta
            lda         _g_r
            clc
            adc         tb
            sta         tb
            bra         @qa
@qx:        lda         _g_hy
            bne         @qd
            lda         _g_hx               ; (East or west: |dy| at most hx dx)
            bmi         @qw
            lda         _g_r
            clc
            adc         sk
            sta         ta
            lda         _g_r
            clc
            adc         scw
            sta         tb
            bra         @qa
@qw:        lda         _g_r
            sec
            sbc         scw
            sta         ta
            lda         _g_r
            sec
            sbc         sk
            sta         tb
            bra         @qa
@qd:        lda         sfy                 ; (A diagonal: the quadrant ahead)
            jmi         @a
            lda         _g_r
            sta         ta
            sta         tb
            lda         _g_hx
            bmi         @qdw
            lda         _g_r
            clc
            adc         scw
            sta         tb
            bra         @qa
@qdw:       lda         _g_r
            sec
            sbc         scw
            sta         ta
@qa:        jsr         hull
@a:         lda         sk                  ; Beside the eyes
            cmp         #2
            bcs         @put
            ldx         _g_r
            dex
            stx         ta
            inx
            inx
            stx         tb
            jsr         hull
@put:       ldx         spj
            lda         hlo
            sta         _s_lo,x
            lda         hhi
            sta         _s_hi,x
            rts

; (ta to tb, if ta isn't past it, in hlo to hhi)
hull:
            lda         tb
            cmp         ta
            bcc         @out
            cmp         hhi
            bcc         @lo
            sta         hhi
@lo:        lda         ta
            cmp         hlo
            bcs         @out
            sta         hlo
@out:       rts

; unsigned char __fastcall__ eye_edge (unsigned char n): 1 if a line from the eyes reaches one of n squares of the view,
; from r_i0, r_j0 on (along the row if r_wi, else down the column), squares in a chunk not made (nothing in the grid) past
; a glance's chunks: those in the look one way's reach, its quarter ahead (view.c's: the chunk made then); their height
; taken as the eyes' own
_eye_edge:
            sta         rk
            jsr         setup
@sq:        lda         _r_i0
            sec
            sbc         _g_r
            sta         dx
            jsr         mag
            sta         adx
            asl         a
            tax
            lda         _r_j0
            sec
            sbc         _g_r
            sta         dy
            jsr         mag
            sta         ady
            asl         a
            tay
            lda         sq,x
            clc
            adc         sq,y
            sta         d2
            lda         sq + 1,x
            adc         sq + 1,y
            sta         d2 + 1
            lda         _g_r2               ; Within its reach, in the quarter ahead
            cmp         d2
            lda         _g_r2 + 1
            sbc         d2 + 1
            bcc         @next
            jsr         quarter
            bcc         @next
            ldx         _r_i0
            lda         _r_j0
            jsr         square
            sta         ptr2
            sty         ptr2 + 1
            ldy         #1
            lda         _g_ez
            sta         (ptr2),y
            jsr         eyeray
            lda         #1
            bcs         @end
@next:      lda         _r_wi
            beq         @down
            inc         _r_i0
            bne         @one                ; (Columns under 63)
@down:      inc         _r_j0
@one:       dec         rk
            jne         @sq
            lda         #0
@end:       ldx         #0
            rts
mag:        bpl         @p
            eor         #$FF
            clc
            adc         #1
@p:         rts

; The line from the eyes to the square at ptr2 (dx, dy; adx, ady): carry set if it's clear
eyeray:
            lda         eye
            sta         reye
            lda         eye + 1
            sta         reye + 1
            lda         _g_ez
            sta         rez
            lda         _g_ez + 1
            sta         rez + 1
            lda         dx
            sta         rdx
            lda         dy
            sta         rdy
            lda         adx
            sta         radx
            lda         ady
            sta         rady
            jmp         ray

; The square (dx, dy) in the quarter ahead (a look one way's: within 45 degrees of the way it faces, g_hx, g_hy):
; carry set if |dx hy - dy hx| is at most dx hx + dy hy
quarter:
            lda         dx
            ldx         _g_hx
            jsr         times
            sta         qf
            lda         dy
            ldx         _g_hy
            jsr         times
            clc
            adc         qf
            bmi         @no                 ; (Behind)
            sta         qf
            lda         dy
            ldx         _g_hx
            jsr         times
            sta         qc
            lda         dx
            ldx         _g_hy
            jsr         times
            sec
            sbc         qc
            bpl         @abs
            eor         #$FF
            clc
            adc         #1
@abs:       sta         qc
            lda         qf
            cmp         qc
            rts
@no:        clc
            rts

; .A times .X (-1, 0 or 1)
times:
            cpx         #0
            beq         @zero
            bpl         @one
            eor         #$FF
            clc
            adc         #1
@one:       rts
@zero:      lda         #0
            rts

; The square at ptr2 (ri, rj) lit by a lamp: within its reach (a square of it), and its own or a clear line to it
; from the light (carry set)
lamps:
            ldx         #0
@lamp:      cpx         _g_nl
            bcc         @one
            clc
            rts
@one:       stx         lk
            lda         ri
            sec
            sbc         _g_li,x
            sta         rdx
            bpl         @rx
            eor         #$FF
            clc
            adc         #1
@rx:        sta         radx
            cmp         _g_lr,x
            beq         @rxok
            bcs         @nope
@rxok:      lda         rj
            sec
            sbc         _g_lj,x
            sta         rdy
            bpl         @ry
            eor         #$FF
            clc
            adc         #1
@ry:        sta         rady
            cmp         _g_lr,x
            beq         @ryok
            bcs         @nope
@ryok:      ora         radx
            bne         @line
            sec                             ; (Its own square)
            rts
@line:      lda         _g_lzl,x
            sta         rez
            lda         _g_lzh,x
            sta         rez + 1
            lda         _g_lj,x             ; (Its square)
            pha
            lda         _g_li,x
            tax
            pla
            jsr         square
            sta         reye
            sty         reye + 1
            jsr         ray
            bcc         @nope
            rts
@nope:      ldx         lk
            inx
            jmp         @lamp

; The line from reye (its height rez) to the square at ptr2 (rdx, rdy; radx, rady): carry set if it's clear
ray:
            lda         rdx                 ; Its steps, along and across (back when it's none: clear ()'s)
            beq         @sxn
            bmi         @sxn
            lda         #2
            sta         sxl
            lda         #0
            sta         sxh
            beq         @sy
@sxn:       lda         #<-2
            sta         sxl
            lda         #>-2
            sta         sxh
@sy:        lda         rdy
            beq         @syn
            bmi         @syn
            lda         #$80
            sta         syl
            lda         #0
            sta         syh
            beq         @e
@syn:       lda         #$80
            sta         syl
            lda         #$FF
            sta         syh
@e:         lda         radx                ; Its error, its steps
            sec
            sbc         rady
            sta         e
            lda         radx
            cmp         rady
            bcs         @n
            lda         rady
@n:         sta         n
            ldy         #1                  ; The rise or fall to the square's floor (tz - ez), and which
            lda         (ptr2),y
            sta         el
            and         #$80
            beq         @pos
            lda         #$FF
@pos:       sta         el + 1
            lda         el
            sec
            sbc         rez
            sta         ad
            lda         el + 1
            sbc         rez + 1
            sta         ad + 1
            lda         #0
            sta         neg
            sta         acc
            sta         acc + 1
            lda         ad + 1
            bpl         @line
            inc         neg
            lda         #0
            sec
            sbc         ad
            sta         ad
            lda         #0
            sbc         ad + 1
            sta         ad + 1
@line:      lda         rez                 ; The line from the eyes' height
            sta         line
            lda         rez + 1
            sta         line + 1
            lda         reye
            sta         ptr1
            lda         reye + 1
            sta         ptr1 + 1
@step:      lda         e                   ; A step: e2 = 2e; along if e2 >= -ady, across if e2 <= adx
            asl         a
            sta         e2
            clc
            adc         rady
            bmi         @across
            lda         e
            sec
            sbc         rady
            sta         e
            lda         ptr1
            clc
            adc         sxl
            sta         ptr1
            lda         ptr1 + 1
            adc         sxh
            sta         ptr1 + 1
@across:    lda         radx
            sec
            sbc         e2
            bmi         @there
            lda         e
            clc
            adc         radx
            sta         e
            lda         ptr1
            clc
            adc         syl
            sta         ptr1
            lda         ptr1 + 1
            adc         syh
            sta         ptr1 + 1
@there:     lda         ptr1                ; The square itself: clear
            cmp         ptr2
            bne         @on
            lda         ptr1 + 1
            cmp         ptr2 + 1
            bne         @on
            sec
            rts
@on:        ldy         #0                  ; Rock, a wall, a shut door: not
            lda         (ptr1),y
            and         #G_OPAQUE
            bne         @no
            lda         acc                 ; The line's height a step on: (ad * k) / n, a step at a time
            clc
            adc         ad
            sta         acc
            lda         acc + 1
            adc         ad + 1
            sta         acc + 1
@dda:       lda         acc
            sec
            sbc         n
            tax
            lda         acc + 1
            sbc         #0
            bcc         @floor
            stx         acc
            sta         acc + 1
            lda         neg
            bne         @down
            inc         line
            bne         @dda
            inc         line + 1
            jmp         @dda
@down:      lda         line
            bne         @dec
            dec         line + 1
@dec:       dec         line
            jmp         @dda
@floor:     ldy         #1                  ; A floor above the line: not
            lda         (ptr1),y
            sta         el
            and         #$80
            beq         @up
            lda         #$FF
@up:        sta         el + 1
            lda         line
            cmp         el
            lda         line + 1
            sbc         el + 1
            bvc         @sign
            eor         #$80
@sign:      bmi         @no
            jmp         @step
@no:        clc
            rts

; The walls, doors and windows round the square at ptr2 (ri, rj) seen too, those in the view
walls:
            ldx         #7
@w:         lda         ri
            clc
            adc         wdx,x
            sec
            sbc         _g_m
            cmp         wlim
            bcs         @skip
            lda         rj
            clc
            adc         wdy,x
            sec
            sbc         _g_m
            cmp         wlim
            bcs         @skip
            lda         ptr2
            clc
            adc         wol,x
            sta         ptr1
            lda         ptr2 + 1
            adc         woh,x
            sta         ptr1 + 1
            ldy         #0
            lda         (ptr1),y
            bit         wall
            beq         @skip
            ora         #G_VIS | G_SEEN
            sta         (ptr1),y
            lda         rj                  ; (Noted: its row and column, the view's)
            clc
            adc         wdy,x
            sec
            sbc         _g_m
            tay
            lda         ri
            clc
            adc         wdx,x
            sec
            sbc         _g_m
            jsr         note
@skip:      dex
            bpl         @w
            rts

; The square at ri, rj marked: its row's marks reach it (noted: the view's column and row, its own)
noted:
            lda         rj
            sec
            sbc         _g_m
            tay
            lda         ri
            sec
            sbc         _g_m
; Column .A of row .Y marked: g_lo[.Y] and g_hi[.Y] reach it (.X kept)
note:
            cmp         _g_lo,y
            bcs         @lo
            sta         _g_lo,y
@lo:        cmp         _g_hi,y
            bcc         @hi
            sta         _g_hi,y
@hi:        rts

; ---- A chunk's run of squares (run_p its squares, run_q their floors) into piece (main RAM's: things.c's; their
; flags, then their floors from piece + 128), the light layer's light on them (light_in), and into a row of the
; grid's (grid_put: run_g, two bytes a square, the grid in the window); or the marks back from the grid's (copied
; into piece as they are) into the chunk

            .export     _run_in, _run_out, _run_clear, _run_p, _run_q, _run_g, _light_in, _run_l, _run_lo, _run_lb
            .export     _grid_put, _grid_fill, _grid_clr
            .import     _piece, _run_d                  ; (view.c's run_d: run_out's T_DRAWN, a square seen now drawn on
                                                        ;   the map; or 0)
            .importzp   ptr3

G_DOOR      = $20                           ; (run_in's in piece: a door or a window, view.c's to look at; G_LAMP
                                            ;   is the grid's alone)

            .bss
_run_p:     .res        2
_run_q:     .res        2
_run_g:     .res        2
_run_l:     .res        2                   ; (light_in's: the light layer's grid, the run's first square's byte,
_run_lo:    .res        1                   ;   1 if it's that byte's high half; the senses' bank)
_run_lb:    .res        1
cnt:        .res        1
doors:      .res        1

            .rodata
kind:       .byte       G_OPAQUE | G_SKIP, G_INSIDE, G_OPAQUE | G_WALL, G_WALL | G_DOOR, 0, G_INSIDE
            .byte       G_WALL | G_DOOR, G_INSIDE, G_INSIDE, G_INSIDE           ; (world.h's T_ROCK ... T_PIT;
            .res        6, 0                                    ;   the rest 0: TILE's four bits)

            .segment    "ROMCODE"
; unsigned char __fastcall__ run_in (unsigned char n): its squares' flags (what each is: kind; G_DOOR, a door or a
; window) into piece, their floors into piece + 128; not 0 if a door or a window is among them
_run_in:
            sta         cnt
            jsr         ptrs
            stz         doors
            ldy         cnt                 ; (From its last square back: farlook's, 2026-12-17, the loop's
            beq         @e                  ;   compare gone)
            dey
@sq:        lda         (ptr1),y
            and         #$0F                ; (TILE's: T_DRAWN above it)
            tax
            lda         kind,x
            sta         _piece,y
            tsb         doors
            lda         (ptr2),y
            sta         _piece + 128,y
            dey
            bpl         @sq
@e:         lda         doors
            and         #G_DOOR
            ldx         #0
            rts

; void __fastcall__ grid_put (unsigned char n): piece's squares (their flags, their floors) into the grid's at run_g
_grid_put:
            sta         cnt
            jsr         ptrs
            ldx         cnt                 ; (From its last square back: farlook's)
            beq         @e
            dex
            txa
            asl         a
            tay
            iny
@sq:        lda         _piece + 128,x
            sta         (ptr3),y
            dey
            lda         _piece,x
            sta         (ptr3),y
            dey
            dex
            bpl         @sq
@e:         rts

; void __fastcall__ grid_fill (unsigned char n): the grid's squares at run_g nothing (outside the stratum, or a chunk
; not made for the lamps' lines)
_grid_fill:
            asl         a
            sta         cnt
            jsr         ptrs
            ldy         #0
@sq:        lda         #G_OPAQUE | G_SKIP
            sta         (ptr3),y
            iny
            lda         #0
            sta         (ptr3),y
            iny
            cpy         cnt
            bne         @sq
            rts

; void __fastcall__ grid_clr (unsigned char n): the grid's squares at run_g not marked (the last view's marks out)
_grid_clr:
            asl         a
            sta         cnt
            jsr         ptrs
            ldy         #0
@sq:        lda         (ptr3),y
            and         #<~(G_VIS | G_SEEN)
            sta         (ptr3),y
            iny
            iny
            cpy         cnt
            bne         @sq
            rts

; void __fastcall__ run_out (unsigned char n): the grid's marks (G_VIS, G_SEEN) into its squares, and one seen now
; drawn too (run_d's T_DRAWN: the map drawn as it goes, view.c's)
_run_out:
            sta         cnt
            jsr         ptrs
@sq:        ldy         #0
            lda         (ptr3),y
            and         #G_VIS | G_SEEN
            beq         @g
            bit         #G_VIS
            beq         @o
            ora         _run_d
@o:         ora         (ptr1),y
            sta         (ptr1),y
@g:         inc         ptr1
            bne         @p
            inc         ptr1 + 1
@p:         lda         ptr3
            clc
            adc         #2
            sta         ptr3
            bcc         @n
            inc         ptr3 + 1
@n:         dec         cnt
            bne         @sq
            rts

; void __fastcall__ run_clear (unsigned char n): its squares no longer seen now (T_VIS)
_run_clear:
            tax
            jsr         ptrs
            ldy         #0
@sq:        lda         (ptr1),y
            and         #<~G_VIS
            sta         (ptr1),y
            iny
            dex
            bne         @sq
            rts

; void __fastcall__ light_in (unsigned char n): the light layer's squares (light.c's grid, at run_l: half a byte
; each, from its low half, or its high, run_lo) into the run's flags (piece): G_LIT where light reaches; the senses'
; bank (run_lb) left in the window
_light_in:
            sta         cnt
            lda         _run_lb
            sta         $00                 ; (The task's bank register)
            lda         _run_l
            sta         ptr1
            lda         _run_l + 1
            sta         ptr1 + 1
            ldy         #0
            ldx         _run_lo
            bne         @hi
@lo:        lda         (ptr1)              ; (The low half: the high half next)
            and         #$0F
            beq         @n1
            lda         _piece,y
            ora         #G_LIT
            sta         _piece,y
@n1:        iny
            cpy         cnt
            beq         @done
@hi:        lda         (ptr1)              ; (The high half: the byte after it next)
            and         #$F0
            beq         @n2
            lda         _piece,y
            ora         #G_LIT
            sta         _piece,y
@n2:        inc         ptr1
            bne         @n3
            inc         ptr1 + 1
@n3:        iny
            cpy         cnt
            bne         @lo
@done:      rts

ptrs:
            lda         _run_p
            sta         ptr1
            lda         _run_p + 1
            sta         ptr1 + 1
            lda         _run_q
            sta         ptr2
            lda         _run_q + 1
            sta         ptr2 + 1
            lda         _run_g
            sta         ptr3
            lda         _run_g + 1
            sta         ptr3 + 1
            rts

; ---- view.c's grid made, a column of chunks at a time, a chunk's rows at a time (rect), moved (grid_shift), and its
; marks put in the chunks or taken out of them (mark_rows): the stratum the view's (v_sn: view.c's stratum () sets it
; and its bounds, v_x0, v_y0, v_h, and the grid's bank, v_look; v_lmode, the light layer's lamps' lines)
;
;   void rect (void);                               the grid's rows r_j0 ... (r_wj of them), its columns from r_i0
;                                                   ;   (r_wi of them): the squares from r_x, r_y (a shut door,
;                                                   ;   but a portcullis, opaque; the light layer's light, but in
;                                                   ;   v_lmode; a chunk not made yet nothing, as outside the
;                                                   ;   stratum)
;   void grid_shift (void);                         the grid moved, sh_dx, sh_dy (each less than sh_w, its size):
;                                                   ;   its square i, j the one at i + sh_dx, j + sh_dy was
;   void __fastcall__ mark_rows (unsigned char u);  the last view's rows' marks (bx0, by0, bw; blo, bhi) put in
;                                                   ;   the chunks (u 0), or taken out (u 1: no longer seen now)
;   unsigned char __fastcall__ band (unsigned x, unsigned x1);  the squares in x's column of chunks, to x1 at most

            .export     _rect, _grid_shift, _mark_rows, _band
            .export     _v_sn, _v_x0, _v_y0, _v_h, _v_look, _v_lmode, _r_x, _r_y, _r_i0, _r_j0, _r_wi, _r_wj
            .export     _lbk, _bx0, _by0, _bw, _blo, _bhi, _sh_dx, _sh_dy, _sh_w
            .import     _at, _cached, _light_grid, _portal_at, _hub_map, _give_way, _at_bank, _at_chunk
            .import     _cx_, _cy_, pusha, pushax, incsp2, _ln_portal
            .importzp   sp

LN_SIGHT    = 0                             ; (line.h's: the eye's line)

            .bss
_v_sn:      .res        1                   ; The stratum, its x0, y0, h
_v_x0:      .res        2
_v_y0:      .res        2
_v_h:       .res        2
_v_look:    .res        1                   ; LOOK_BANK
_v_lmode:   .res        1
_r_x:       .res        2                   ; (rect's)
_r_y:       .res        2
_r_i0:      .res        1
_r_j0:      .res        1
_r_wi:      .res        1
_r_wj:      .res        1
_lbk:       .res        1                   ; (The chunk its light's grid is of: its bank, its place; the grid)
lck:        .res        2
lgp:        .res        2
_bx0:       .res        2                   ; The last view's squares: from bx0, by0, bw each way (0: none), each
_by0:       .res        2                   ;   row's marks from blo to bhi (0xFF: none)
_bw:        .res        1
_blo:       .res        63
_bhi:       .res        63
_sh_dx:     .res        1                   ; (grid_shift's)
_sh_dy:     .res        1
_sh_w:      .res        1
bq:         .res        2                   ; (A square's x, and the last's: band's)
bq1:        .res        2
bqn:        .res        1
rx1:        .res        2                   ; (rect's: the last column's x; the rows' end; the row, its y,
rj1:        .res        1                   ;   from the stratum's y0; the chunk's rows, the row in them; the
gj:         .res        1                   ;   columns, their first's byte in the row; the chunk's square)
ryy:        .res        2
roy:        .res        2
rk:         .res        1
rr:         .res        1
rn:         .res        1
rc:         .res        1
rp:         .res        2
ra:         .res        1
tl:         .res        1
th:         .res        1
rco:        .res        1                   ; (rspan's: the row's squares made, from rco in the band, rcn of them; the
rcn:        .res        1                   ;   band's first column and past its last, in the view's; the first's x
sc0:        .res        1                   ;   in its chunk, rxo)
sc1:        .res        1
rxo:        .res        1
mun:        .res        1                   ; (mark_rows's)
mj:         .res        1
mi:         .res        1
mn:         .res        1
mcnt:       .res        1
sax:        .res        1                   ; (grid_shift's)
say:        .res        1
sf:         .res        1
st:         .res        1
snb:        .res        1
sj:         .res        1

            .segment    "ROMCODE"
; band (x, x1): x1 in .A .X, x on the C stack
_band:
            sta         bq1
            stx         bq1 + 1
            ldy         #0
            lda         (sp),y
            sta         bq
            iny
            lda         (sp),y
            sta         bq + 1
            jsr         bandq
            ldx         #0
            jmp         incsp2

; The squares from bq in its column of chunks, to bq1 at most: CW - ((x - x0) & (CW - 1)), or x1 - x + 1, in .A
bandq:
            lda         bq
            sec
            sbc         _v_x0
            and         #31
            eor         #31
            clc
            adc         #1
            sta         bqn
            lda         bq1
            sec
            sbc         bq
            tay
            lda         bq1 + 1
            sbc         bq + 1
            bne         @n
            iny
            beq         @n
            cpy         bqn
            bcs         @n
            tya
            rts
@n:         lda         bqn
            rts

; (The stratum, bq, and ryy on the C stack, ryy in .A .X: at ()'s, cached ()'s arguments)
pushq:
            lda         _v_sn
            jsr         pusha
            lda         bq
            ldx         bq + 1
            jsr         pushax
            lda         ryy
            ldx         ryy + 1
            rts

; run_g the grid's row gj + rr, its byte rc and rco's squares on: $8000 + row * 128 + rc + 2 rco
rowg:
            lda         rco
            asl         a
            clc
            adc         rc
            sta         tl
            lda         gj
            clc
            adc         rr
            lsr         a
            tax
            lda         #0
            ror         a
            clc
            adc         tl
            sta         _run_g
            txa
            ora         #$80
            sta         _run_g + 1
            rts

; The band's squares of the grid's row gj + rr to make: v_span's (a look one way's), those of the row's span, blo to
; bhi, within the band's columns (rc / 2 on, rn of them), from rco in the band, rcn of them (carry set: none); else
; them all.  rxo the first's x in its chunk (at ()'s cx_ on)
rspan:
            lda         _v_span
            bne         @span
            stz         rco
            lda         rn
            sta         rcn
            bra         @x
@span:      lda         gj
            clc
            adc         rr
            tax
            lda         rc
            lsr         a
            sta         sc0
            clc
            adc         rn
            sta         sc1
            lda         _blo,x              ; (Its first: the greater)
            cmp         sc0
            bcs         @lo
            lda         sc0
@lo:        sta         rco
            lda         _bhi,x              ; (Its last: the less)
            cmp         sc1
            bcc         @hi
            lda         sc1
            dec         a
@hi:        sec
            sbc         rco
            bcc         @none
            inc         a
            sta         rcn
            lda         rco
            sec
            sbc         sc0
            sta         rco
@x:         lda         _cx_
            clc
            adc         rco
            sta         rxo
            clc
            rts
@none:      sec
            rts

; The doors and windows in piece's rn squares (run_in's G_DOOR): its mark out, and one the eye's line doesn't pass
; opaque (a door shut, a window's shutters closed: line.inc's ln_portal, every line's rule; portal_at (), the chunk in
; the window: its row rr from at ()'s cy_)
rdoors:
            lda         #0
            sta         ra
@d:         ldy         ra
            lda         _piece,y
            and         #G_DOOR
            beq         @dn
            lda         _piece,y
            and         #<~G_DOOR
            sta         _piece,y
            lda         rxo
            clc
            adc         ra
            jsr         pusha
            lda         _cy_
            clc
            adc         rr
            jsr         _portal_at
            sta         ptr1
            stx         ptr1 + 1
            ora         ptr1 + 1
            beq         @dn
            lda         ptr1                ; (Its pointer, .X still its high byte)
            jsr         pushax
            lda         #LN_SIGHT
            jsr         _ln_portal
            tax
            bne         @dn
            ldy         ra
            lda         _piece,y
            ora         #G_OPAQUE
            sta         _piece,y
@dn:        inc         ra
            lda         ra
            cmp         rcn
            bcc         @d
            rts

_rect:
            lda         _r_x                ; The last column's x, the rows' end, the first column
            clc
            adc         _r_wi
            sta         rx1
            lda         _r_x + 1
            adc         #0
            sta         rx1 + 1
            lda         rx1
            bne         @x1
            dec         rx1 + 1
@x1:        dec         rx1
            lda         _r_j0
            clc
            adc         _r_wj
            sta         rj1
            lda         _r_x
            sta         bq
            lda         _r_x + 1
            sta         bq + 1
            lda         rx1
            sta         bq1
            lda         rx1 + 1
            sta         bq1 + 1
            lda         _r_i0
            asl         a
            sta         rc
@band:      jsr         _give_way           ; A column of chunks: its squares (giving way to the UI's command)
            jsr         bandq
            sta         rn
            lda         _r_j0
            sta         gj
            lda         _r_y
            sta         ryy
            lda         _r_y + 1
            sta         ryy + 1
@seg:       lda         ryy                 ; A chunk's rows: those left in it (in the stratum or out of it),
            sec
            sbc         _v_y0
            sta         roy
            lda         ryy + 1
            sbc         _v_y0 + 1
            sta         roy + 1
            lda         roy
            and         #31
            eor         #31
            clc
            adc         #1
            sta         rk
            lda         roy
            cmp         _v_h
            lda         roy + 1
            sbc         _v_h + 1
            bcs         @kj
            lda         _v_h
            sec
            sbc         roy
            tay
            lda         _v_h + 1
            sbc         roy + 1
            bne         @kj
            cpy         rk
            bcs         @kj
            sty         rk
@kj:        lda         rj1                 ;   the rect's at most
            sec
            sbc         gj
            cmp         rk
            bcs         @k
            sta         rk
@k:         lda         _v_span             ; (A look one way's: none of its rows' squares to make, passed over)
            beq         @kgo
            stz         rr
@ks:        jsr         rspan
            bcc         @kgo
            inc         rr
            lda         rr
            cmp         rk
            bcc         @ks
            jmp         @segn
@kgo:       jsr         pushq               ; Its chunk: one the cache has (view.c's: made as the eyes reach it)
            jsr         _cached
            cmp         #0
            jeq         @fill
            jsr         pushq
            jsr         _at
            sta         rp
            stx         rp + 1
            ora         rp + 1
            jeq         @fill
            lda         _v_lmode
            bne         @rows
            lda         _at_bank            ; Its light's grid: found once a chunk, each look
            cmp         _lbk
            bne         @lg
            lda         _at_chunk
            cmp         lck
            bne         @lg
            lda         _at_chunk + 1
            cmp         lck + 1
            beq         @rows
@lg:        lda         _at_bank
            sta         _lbk
            lda         _at_chunk
            sta         lck
            lda         _at_chunk + 1
            sta         lck + 1
            jsr         pushq
            jsr         pushax
            lda         #0
            jsr         _light_grid
            sta         lgp
            stx         lgp + 1
@rows:      lda         #0
            sta         rr
@row:       jsr         rspan               ; A row: its squares (those of its span), a chunk's rows CW apart (its
            jcs         @rn                 ;   floors CW * CW on),
            lda         _at_bank
            jsr         _hub_map
            lda         rp
            clc
            adc         rco
            sta         _run_p
            sta         _run_q
            lda         rp + 1
            adc         #0
            sta         _run_p + 1
            clc
            adc         #4
            sta         _run_q + 1
            lda         rcn
            jsr         _run_in
            cmp         #0
            beq         @lit
            jsr         rdoors              ;   its doors,
@lit:       lda         _v_lmode            ;   its light (lgp + (cy_ + rr) * 16 + rxo / 2),
            bne         @put
            lda         lgp
            ora         lgp + 1
            beq         @put
            lda         _cy_
            clc
            adc         rr
            sta         tl
            lsr         a
            lsr         a
            lsr         a
            lsr         a
            sta         th
            lda         tl
            asl         a
            asl         a
            asl         a
            asl         a
            sta         tl
            lda         rxo
            lsr         a
            ora         tl
            clc
            adc         lgp
            sta         _run_l
            lda         th
            adc         lgp + 1
            sta         _run_l + 1
            lda         rxo
            and         #1
            sta         _run_lo
            lda         rcn
            jsr         _light_in
@put:       lda         _v_look             ;   into the grid
            jsr         _hub_map
            jsr         rowg
            lda         rcn
            jsr         _grid_put
@rn:        lda         rp
            clc
            adc         #32
            sta         rp
            bcc         @rr
            inc         rp + 1
@rr:        inc         rr
            lda         rr
            cmp         rk
            jcc         @row
@segn:      lda         gj                  ; The next chunk's rows
            clc
            adc         rk
            sta         gj
            lda         ryy
            clc
            adc         rk
            sta         ryy
            bcc         @sj
            inc         ryy + 1
@sj:        lda         gj
            cmp         rj1
            jcc         @seg
            lda         bq                  ; The next column of chunks
            clc
            adc         rn
            sta         bq
            bcc         @bc
            inc         bq + 1
@bc:        lda         rn
            asl         a
            clc
            adc         rc
            sta         rc
            lda         rx1
            cmp         bq
            lda         rx1 + 1
            sbc         bq + 1
            jcs         @band
            rts
@fill:      lda         _v_look             ; (Nothing: outside the stratum, or not made)
            jsr         _hub_map
            lda         #0
            sta         rr
@f:         jsr         rspan
            bcs         @fn
            jsr         rowg
            lda         rcn
            jsr         _grid_fill
@fn:        inc         rr
            lda         rr
            cmp         rk
            bcc         @f
            jmp         @segn

; (ptr1 the grid's row .A, its byte sf; ptr2 the same, st)
srow:
            lsr         a
            tax
            lda         #0
            ror         a
            clc
            adc         sf
            sta         ptr1
            txa
            ora         #$80
            sta         ptr1 + 1
            rts
drow:
            lsr         a
            tax
            lda         #0
            ror         a
            clc
            adc         st
            sta         ptr2
            txa
            ora         #$80
            sta         ptr2 + 1
            rts
; (snb bytes from ptr1 to ptr2, back to front if it's moved right: a row to itself)
scopy:
            ldy         snb
            beq         @r
            lda         _sh_dx
            bmi         @back
            ldy         #0
@f:         lda         (ptr1),y
            sta         (ptr2),y
            iny
            cpy         snb
            bne         @f
@r:         rts
@back:      dey
            lda         (ptr1),y
            sta         (ptr2),y
            cpy         #0
            bne         @back
            rts

_grid_shift:
            lda         _sh_dx              ; Its rows' bytes kept, from sf to st: 2 (w - |dx|)
            bpl         @ax
            eor         #$FF
            clc
            adc         #1
@ax:        sta         sax
            asl         a
            tax
            lda         #0
            sta         sf
            sta         st
            lda         _sh_dx
            beq         @nb
            bmi         @tn
            stx         sf
            jmp         @nb
@tn:        stx         st
@nb:        lda         _sh_w
            sec
            sbc         sax
            asl         a
            sta         snb
            lda         _sh_dy
            bpl         @ay
            eor         #$FF
            clc
            adc         #1
@ay:        sta         say
            lda         _sh_dy
            bmi         @up
            lda         #0                  ; (Moved down: row j from j + |dy|, from the top)
            sta         sj
@dn:        lda         sj
            clc
            adc         say
            cmp         _sh_w
            bcs         @done
            jsr         srow
            lda         sj
            jsr         drow
            jsr         scopy
            inc         sj
            jmp         @dn
@up:        lda         _sh_w               ; (Up: row j from j - |dy|, from the bottom)
            sta         sj
@u:         dec         sj
            lda         sj
            cmp         say
            bcc         @done
            sec
            sbc         say
            jsr         srow
            lda         sj
            jsr         drow
            jsr         scopy
            jmp         @u
@done:      rts

_mark_rows:
            sta         mun
            lda         #0
            sta         mj
@r:         lda         mj                  ; Each row of the last view's, its marks
            cmp         _bw
            jcs         @done
            tax
            lda         _blo,x
            cmp         #$FF
            jeq         @nr
            jsr         _give_way
            ldx         mj
            lda         _blo,x              ; (From bx0 + blo, row by0 + j, bhi - blo + 1 squares)
            sta         mi
            clc
            adc         _bx0
            sta         bq
            lda         _bx0 + 1
            adc         #0
            sta         bq + 1
            lda         _bhi,x
            sec
            sbc         _blo,x
            clc
            adc         #1
            sta         mn
            lda         mj
            clc
            adc         _by0
            sta         ryy
            lda         _by0 + 1
            adc         #0
            sta         ryy + 1
@seg:       lda         bq                  ; A chunk's of them
            clc
            adc         mn
            sta         bq1
            lda         bq + 1
            adc         #0
            sta         bq1 + 1
            lda         bq1
            bne         @b1
            dec         bq1 + 1
@b1:        dec         bq1
            jsr         bandq
            sta         rk
            lda         mun
            bne         @at
            lda         _v_look             ; (The grid's marks into piece)
            jsr         _hub_map
            lda         mj
            lsr         a
            tax
            lda         #0
            ror         a
            sta         ptr1
            lda         mi
            asl         a
            clc
            adc         ptr1
            sta         ptr1
            txa
            ora         #$80
            sta         ptr1 + 1
            lda         rk
            asl         a
            sta         mcnt
            ldy         #0
@cp:        lda         (ptr1),y
            sta         _piece,y
            iny
            cpy         mcnt
            bne         @cp
@at:        jsr         pushq
            jsr         _at
            sta         _run_p
            stx         _run_p + 1
            ora         _run_p + 1
            beq         @nx
            lda         #<_piece
            sta         _run_g
            lda         #>_piece
            sta         _run_g + 1
            lda         rk
            ldx         mun
            bne         @clr
            jsr         _run_out
            jmp         @nx
@clr:       jsr         _run_clear
@nx:        lda         mn
            sec
            sbc         rk
            sta         mn
            beq         @nr
            lda         bq
            clc
            adc         rk
            sta         bq
            bcc         @mi
            inc         bq + 1
@mi:        lda         mi
            clc
            adc         rk
            sta         mi
            jmp         @seg
@nr:        inc         mj
            jmp         @r
@done:      rts

; ---- The light layer's lamps' lines kept (light.c's lamp_on, farlook's, 2026-12-21): each lamp's as a request cast
; them (its key, lc_k: its square, its reach, which of the chunks its squares are in were made, a bit each, and its
; stratum; then its squares, a bit each, G_LAMP, a row after another, from a byte's high bit), so that a lamp
; whose reach comes into four chunks is cast once, not four times; a reach of more than LC_R not kept, its rows
; taken from the grid's as it lights each chunk
;
;   unsigned char __fastcall__ lc_find (const struct lsrc* l);  lamp l's (lc_k, its stratum set first; its grid,
;                                   ;   lc_gx, lc_gy, lc_w) lines kept: lc_c them (not 0); else 0, a place for them
;                                   ;   (lc_c; none, 0: a reach of more than LC_R), to be cast (lc_new)
;   void lc_apply (void);           their light on the chunk (light.c's grid, g_, in the senses' bank, run_lb): each
;                                   ;   square of theirs in it (lc_gx, lc_gy, the grid's first square in the chunk's;
;                                   ;   lc_w each way) a line reaches lit, as light.c's lit () (2 (r - d) + 1, d the
;                                   ;   further way from the lamp); cast just now (lc_new), kept first (lc_c), with
;                                   ;   the look's grid in the window

            .export     _lc_find, _lc_apply, _lc_k, _nlc, _lc_w, _lc_gx, _lc_gy
            .import     _g_
            .importzp   tmp1, tmp2, tmp3, tmp4, sreg, regsave, ptr4

LC_R        = 6                             ; (light.c's)
LC_KEY      = 7
LC_SIZE     = LC_KEY + ((2 * LC_R + 1) * (2 * LC_R + 1) + 7) / 8
NLS         = 8                             ; (light.h's)
CW          = 32                            ; (A chunk's squares each way)

            .bss
lc:         .res        NLS * LC_SIZE
_lc_k:      .res        LC_KEY              ; (x, y, r, cm, sn)
_nlc:       .res        1
_lc_w:      .res        1
_lc_gx:     .res        2
_lc_gy:     .res        2
lc_c:       .res        2
lc_new:     .res        1
lt:         .res        1                   ; (lc_find's corner)

clp         = regsave                       ; (lc_apply's, the runtime's zero page: the columns in the chunk, from and
lrb         = sreg                          ;   to past, then the rows; a row's bytes, its bits in piece, lrow; the
lj          = tmp1                          ;   row; its distance from the lamp's; a square's light; a byte)
le          = tmp2
lv          = tmp3
lb          = tmp4
lo          = ptr4                          ; (A row's first bit in its bits, ptr2: lc_c's kept, or lrow's)
lrow        = _piece

            .rodata
lmask:      .byte       $80, $40, $20, $10, $08, $04, $02, $01

            .segment    "ROMCODE"
_lc_find:
            sta         ptr1                ; (Its key: its square, its reach)
            stx         ptr1 + 1
            ldy         #4
@cp:        lda         (ptr1),y
            sta         _lc_k,y
            dey
            bpl         @cp
            lda         _lc_k + 4           ; (Its grid: 2 r + 1 each way, from x - r, y - r)
            asl
            ina
            sta         _lc_w
            ldx         #2
@g:         lda         _lc_k,x
            sec
            sbc         _lc_k + 4
            sta         _lc_gx,x
            lda         _lc_k + 1,x
            sbc         #0
            sta         _lc_gx + 1,x
            dex
            dex
            bpl         @g
            stz         _lc_k + 5           ; (Its grid's corners' chunks made, a bit each)
            lda         #3
            sta         lt
@cm:        lda         _lc_k + 6
            jsr         pusha
            lda         #1
            ldx         #0
            jsr         lcor
            jsr         pushax
            lda         #2
            ldx         #2
            jsr         lcor
            jsr         _cached
            cmp         #1
            rol         _lc_k + 5
            dec         lt
            bpl         @cm
            lda         #<lc
            sta         ptr2
            lda         #>lc
            sta         ptr2 + 1
            ldx         _nlc
@e:         dex
            bmi         @none
            ldy         #LC_KEY - 1
@c:         lda         (ptr2),y
            cmp         _lc_k,y
            bne         @nx
            dey
            bpl         @c
            stz         lc_new              ; (Found)
            ldx         #1
            bra         @set
@nx:        lda         ptr2
            clc
            adc         #LC_SIZE
            sta         ptr2
            bcc         @e
            inc         ptr2 + 1
            bra         @e
@none:      lda         #1
            sta         lc_new
            lda         _lc_k + 4
            cmp         #LC_R + 1
            bcs         @no                 ; (Too far a reach: not kept)
            ldx         _nlc                ; (The next place, or the last's again)
            cpx         #NLS
            bcc         @nw
            lda         ptr2
            sbc         #LC_SIZE            ; (C 1)
            sta         ptr2
            bcs         @k
            dec         ptr2 + 1
            bra         @k
@nw:        inc         _nlc
@k:         ldy         #LC_KEY - 1
@kc:        lda         _lc_k,y
            sta         (ptr2),y
            dey
            bpl         @kc
            ldx         #0
@set:       lda         ptr2
            sta         lc_c
            lda         ptr2 + 1
            sta         lc_c + 1
            txa
            ldx         #0
            rts
@no:        stz         lc_c + 1            ; (None)
            lda         #0
            tax
            rts

; Corner lt's x (a 1, x 0) or y (a 2, x 2): .A .X
lcor:       and         lt
            beq         @z
            lda         _lc_w
            dea
@z:         clc
            adc         _lc_gx,x
            pha
            lda         _lc_gx + 1,x
            adc         #0
            tax
            pla
            rts

; The columns (x 0) or the rows (x 2) of the lamp's grid in the chunk: from clp,x to clp+1,x (its first square from
; the chunk's lc_gx,x, -lc_w + 1 to CW - 1: light.c's make's)
lclip:      lda         _lc_gx + 1,x
            bne         @neg
            stz         clp,x
            lda         #CW
            sec
            sbc         _lc_gx,x
            bra         @w
@neg:       lda         #0
            sec
            sbc         _lc_gx,x
            sta         clp,x
            adc         #CW                 ; (C 0: lc_gx,x not -256)
@w:         cmp         _lc_w
            bcc         @s
            lda         _lc_w
@s:         sta         clp + 1,x
            rts

; ptr1: row lj of the look's grid (GRID + lj * 128); y 0
lgrow:      lda         lj
            lsr
            ora         #$80
            sta         ptr1 + 1
            lda         #0
            ror
            sta         ptr1
            ldy         #0
            rts

; Row lj of the look's grid's (in the window): its squares' G_LAMP into lrow (lrb bytes), a bit each
lrowof:     jsr         lgrow
            ldx         #0
@b:         lda         #1
            sta         lb
@t:         lda         (ptr1),y
            and         #G_LAMP
            cmp         #1
            rol         lb
            iny
            iny
            bcc         @t
            lda         lb
            sta         lrow,x
            inx
            cpx         lrb
            bcc         @b
            rts

_lc_apply:
            ldx         #0
            jsr         lclip
            ldx         #2
            jsr         lclip
            lda         _lc_w
            clc
            adc         #7
            lsr
            lsr
            lsr
            sta         lrb
            lda         lc_c                ; (ptr2: its bits, kept)
            clc
            adc         #LC_KEY
            sta         ptr2
            lda         lc_c + 1
            beq         @rows               ; (Not kept)
            adc         #0
            sta         ptr2 + 1
            lda         lc_new
            beq         @rows
            lda         _v_look             ; (Cast just now: its squares kept, a row after another, from the look's
            jsr         _hub_map            ;   grid; lb the byte filled, its first bit a 1 out as it's full; lv its
            stz         lv                  ;   place)
            lda         #1
            sta         lb
            stz         lj
@k:         jsr         lgrow
            ldx         _lc_w
@kt:        lda         (ptr1),y
            and         #G_LAMP
            cmp         #1
            rol         lb
            bcc         @kn
            phy
            ldy         lv
            lda         lb
            sta         (ptr2),y
            inc         lv
            ply
            lda         #1
            sta         lb
@kn:        iny
            iny
            dex
            bne         @kt
            inc         lj
            lda         lj
            cmp         _lc_w
            bcc         @k
            lda         lb                  ; (The last byte's, zeros after)
            cmp         #1
            beq         @rows
@kf:        asl         lb
            bcc         @kf
            ldy         lv
            lda         lb
            sta         (ptr2),y
@rows:      lda         clp + 2
            sta         lj
@r:         lda         lj
            cmp         clp + 3
            jcs         @done
            lda         lc_c + 1
            beq         @g
            lda         #0                  ; (Its row, kept: from bit lj * lc_w)
            ldx         lj
            beq         @o
@om:        clc
            adc         _lc_w
            dex
            bne         @om
@o:         sta         lo
            bra         @l
@g:         lda         _v_look             ; (From the look's grid, into lrow)
            jsr         _hub_map
            jsr         lrowof
            lda         #<lrow
            sta         ptr2
            lda         #>lrow
            sta         ptr2 + 1
            stz         lo
@l:         lda         _run_lb
            sta         $00
            lda         lj                  ; (le: how far the row is from the lamp's)
            jsr         ldist
            sta         le
            lda         _lc_gy              ; (ptr3: the chunk's row's bytes, g_ + (lc_gy + lj) * 16)
            clc
            adc         lj
            tax
            lsr
            lsr
            lsr
            lsr
            sta         lb
            txa
            asl
            asl
            asl
            asl
            clc
            adc         _g_
            sta         ptr3
            lda         lb
            adc         _g_ + 1
            sta         ptr3 + 1
            ldx         clp
@s:         cpx         clp + 1
            bcs         @nr
            txa                             ; (Its bit, lo + x)
            clc
            adc         lo
            pha
            lsr
            lsr
            lsr
            tay
            lda         (ptr2),y
            sta         lb
            pla
            and         #7
            tay
            lda         lmask,y
            and         lb
            beq         @ns
            txa                             ; (Reached: 2 (r - the further way) + 1)
            jsr         ldist
            cmp         le
            bcs         @m
            lda         le
@m:         eor         #$FF
            sec
            adc         _lc_k + 4
            asl
            ora         #1
            sta         lv
            txa                             ; (Its byte, its half: the high one if its column's odd)
            clc
            adc         _lc_gx
            lsr
            tay
            bcs         @hi
            lda         (ptr3),y
            and         #$0F
            cmp         lv
            bcs         @ns
            lda         (ptr3),y
            and         #$F0
            ora         lv
            sta         (ptr3),y
            bra         @ns
@hi:        lda         (ptr3),y
            lsr
            lsr
            lsr
            lsr
            cmp         lv
            bcs         @ns
            lda         lv
            asl
            asl
            asl
            asl
            sta         lb
            lda         (ptr3),y
            and         #$0F
            ora         lb
            sta         (ptr3),y
@ns:        inx
            bra         @s
@nr:        inc         lj
            jmp         @r
@done:      rts

; |a - r|
ldist:      sec
            sbc         _lc_k + 4
            bcs         @p
            eor         #$FF
            adc         #1                  ; (C 0)
@p:         rts
