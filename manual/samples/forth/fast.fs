\ fast.fs - the same job in HyForth and in machine code: count to 10,000, ten times
lib hydra  lib asm
10 constant laps
variable result
variable old-x

: count-up ( -- ) 0  10000 0 do 1+ loop  result ! ;

code count-fast ( -- )
        stx {old-x}     ; HyForth needs X, so put it aside
        ldx #0          ; X and Y together: a 16-bit count
        ldy #0
again:  inx             ; Add 1 to the low byte ...
        bne skip
        iny             ; ... and when it goes round to 0, to the high byte
skip:   cpx #$10        ; 10,000 is $2710: stop when X is $10 and Y is $27
        bne again
        cpy #$27
        bne again
        stx {result}    ; The low byte of the answer ...
        sty {result}+1  ; ... and the high byte
        ldx {old-x}
        end-code

: race ( xt -- )                \ Run a word ten times, and time it
  sys-ticks swap
  laps 0 do dup execute loop drop
  sys-ticks swap -
  ." counted to " result @ .  ." in " 5 * . ." thousandths of a second" cr ;

.( HyForth ) ' count-up race
.( Machine code ) ' count-fast race
