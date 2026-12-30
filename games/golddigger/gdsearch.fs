\ gdsearch.fs - Gold Digger: the pursuers' search (the speed test's design: the floor's columns rated, the column
\ walks and ladder scans as code words), on gdrules.fs's maps.  Loaded by gd.fs, after gdrules.fs.
decimal
\ The search's words in a code bank of their own, so its calls to cand are near (gdrules.fs's gd-pad)
: gd-pad2 [ here negate 40960 + 2047 - 0 max allot ] ;

\ ---- The search: the pursuer's tile gx gy, the miner's rx ry rf (falling) -> 0 none, 1 left, 2 right, 3 up, 4 down,
\ 6 the miner's tile.  The same row with nothing to fall through between: straight at the miner.  Else each column of
\ the pursuer's floor (out to where it would fall) is rated by the row a way down or up it reaches: in the miner's
\ row its distance, else 100 + the rows above the miner or 200 + the rows below, times 64, plus its distance; the
\ least wins (its own column first, then the left ones, then the right).
variable q-d  variable q-a  variable q-r  variable q-h  variable q-l  variable q-i  variable qb
variable la  variable ld  variable dmin  variable umx
variable a0  variable dry  variable best  variable bcol  variable bdir  variable plim
code gdscan ( -- )  \ the code words, a jump table first (each name below jumps to its entry)
 jmp e_row_ok
 jmp e_cand
 jmp e_lside
 jmp e_rside
e_row_ok:
 lda $23,x
 sta $62
 lda $43,x
 sta $63
 lda $22,x
 sta {qb}
 lda $42,x
 sta {qb}+1
 inx
 lda {qb}
 cmp $62
 lda {qb}+1
 sbc $63
 bcc @left
@right: lda $62
 clc
 adc #32
 sta $62
 bcc @r1
 inc $63
@r1: lda ($62)
 and #8
 beq @no
 lda $62
 cmp {qb}
 bne @right
 lda $63
 cmp {qb}+1
 bne @right
 bra @yes
@left: lda $62
 sec
 sbc #32
 sta $62
 bcs @l1
 dec $63
@l1: lda ($62)
 and #8
 beq @no
 lda $62
 cmp {qb}
 bne @left
 lda $63
 cmp {qb}+1
 bne @left
@yes: lda #255
 sta $22,x
 sta $42,x
 rts
@no: stz $22,x
 stz $42,x
 rts
e_cand:
 lda $22,x
 sta {q-d}
 lda $23,x
 sta $62
 sta {q-a}
 lda $43,x
 sta $63
 sta {q-a}+1
 inx
 inx
 lda ($62)
 and #$80
 bne @down
 jmp @nodown
@down: ldy #1
@dl: lda ($62),y
 and #$30
 beq @dn
 cpy {dmin}
 bcs @dd
@dn: iny
 lda ($62),y
 lsr a
 bcc @dl
 dey
@dd: tya
 sec
 sbc {dry}
 beq @ina
 bmi @aba
 clc
 adc #200
 bra @hva
@aba: eor #255
 clc
 adc #101
 bra @hva
@ina: lda #1
 sta {q-i}
 lda {q-d}
 bra @h2a
@hva: stz {q-i}
@h2a: sta {q-r}
 lsr a
 lsr a
 sta {q-h}
 lda {q-r}
 asl a
 asl a
 asl a
 asl a
 asl a
 asl a
 ora {q-d}
 sta {q-l}
 cmp {best}
 lda {q-h}
 sbc {best}+1
 bcs @nba
 lda {q-l}
 sta {best}
 lda {q-h}
 sta {best}+1
 lda {q-a}
 sta {bcol}
 lda {q-a}+1
 sta {bcol}+1
 lda #4
 sta {bdir}
 stz {bdir}+1
 lda #99
 ldy {q-i}
 beq @pla
 lda {q-d}
@pla: sta {plim}
 stz {plim}+1
@nba:
@nodown: lda {q-a}
 sta $62
 lda {q-a}+1
 sta $63
 lda ($62)
 and #2
 bne @up
 rts
@up: lda $62
 sec
 sbc #16
 sta $62
 lda $63
 sbc #0
 sta $63
 ldy #16
@ul: lda ($62),y
 and #2
 beq @ud
 dey
 lda ($62),y
 lsr a
 bcs @uu
 lda ($62),y
 and #$30
 beq @ul
 cpy {umx}
 bcs @ul
 bra @ud
@uu: iny
@ud: cpy #16
 beq @end2
 tya
 sec
 sbc #16
 sec
 sbc {dry}
 beq @inb
 bmi @abb
 clc
 adc #200
 bra @hvb
@abb: eor #255
 clc
 adc #101
 bra @hvb
@inb: lda #1
 sta {q-i}
 lda {q-d}
 bra @h2b
@hvb: stz {q-i}
@h2b: sta {q-r}
 lsr a
 lsr a
 sta {q-h}
 lda {q-r}
 asl a
 asl a
 asl a
 asl a
 asl a
 asl a
 ora {q-d}
 sta {q-l}
 cmp {best}
 lda {q-h}
 sbc {best}+1
 bcs @nbb
 lda {q-l}
 sta {best}
 lda {q-h}
 sta {best}+1
 lda {q-a}
 sta {bcol}
 lda {q-a}+1
 sta {bcol}+1
 lda #3
 sta {bdir}
 stz {bdir}+1
 lda #99
 ldy {q-i}
 beq @plb
 lda {q-d}
@plb: sta {plim}
 stz {plim}+1
@nbb:
@end2:
 rts
e_lside:
 lda {a0}
 sta {la}
 lda {a0}+1
 sta {la}+1
 lda #1
 sta {ld}
@loop: lda {ld}
 cmp {plim}
 bcs @out
 lda {la}
 sec
 sbc #32
 sta {la}
 sta $62
 lda {la}+1
 sbc #0
 sta {la}+1
 sta $63
 lda ($62)
 lsr a
 bcs @out
 lda ($62)
 and #$82
 beq @nc
 dex
 lda {la}
 sta $22,x
 lda {la}+1
 sta $42,x
 dex
 lda {ld}
 sta $22,x
 stz $42,x
 jsr e_cand
 lda {la}
 sta $62
 lda {la}+1
 sta $63
@nc: lda ($62)
 and #8
 beq @out
 inc {ld}
 bra @loop
@out:
 rts
e_rside:
 lda {a0}
 sta {la}
 lda {a0}+1
 sta {la}+1
 lda #1
 sta {ld}
@loop: lda {ld}
 cmp {plim}
 bcs @out
 lda {la}
 clc
 adc #32
 sta {la}
 sta $62
 lda {la}+1
 adc #0
 sta {la}+1
 sta $63
 lda ($62)
 lsr a
 bcs @out
 lda ($62)
 and #$82
 beq @nc
 dex
 lda {la}
 sta $22,x
 lda {la}+1
 sta $42,x
 dex
 lda {ld}
 sta $22,x
 stz $42,x
 jsr e_cand
 lda {la}
 sta $62
 lda {la}+1
 sta $63
@nc: lda ($62)
 and #8
 beq @out
 inc {ld}
 bra @loop
@out:
 rts
end-code
' gdscan 4 + @ constant gds   \ (its code, in this bank: the jumps at 3 bytes each)
: row-ok ( a b -- f )  [ 76 c, gds 0 + , ] ;
: cand ( a d -- )  [ 76 c, gds 3 + , ] ;
: lside ( -- )  [ 76 c, gds 6 + , ] ;
: rside ( -- )  [ 76 c, gds 9 + , ] ;
' gdscan ' rside in-bank
: search ( -- dir )
  gy @ ry @ = rf @ 0= and if
    gx @ rx @ = if 6 exit then
    gx @ gy @ fa rx @ gy @ fa row-ok if rx @ gx @ < if 1 else 2 then exit then
  then
  gx @ gy @ fa a0 !  ry @ gy @ - dup dry !  dup 0 max dmin !  17 + umx !
  32767 best !  0 bdir !  29 plim !
  a0 @ 0 cand  lside  rside
  best @ 32767 = if 0 exit then
  bcol @ a0 @ - ?dup if 0< if 1 else 2 then else bdir @ then ;
' search 'search !
