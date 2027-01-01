\ sum.fs - add up the numbers 1 to n in A
lib asm
variable carry   0 carry !

code sum ( n -- sum )
        lda #0          ; n itself is the count: it's at $22,x
again:  clc
        adc $22,x       ; Add the count to A ...
        bcs over        ; ... and stop, with C set, if A went past 255
        dec $22,x       ; One less
        bne again
over:   sta $22,x       ; The answer goes back in n's place
        lda #0
        rol a           ; C, as a 0 or a 1
        sta {carry}
        end-code

: show ( -- )                   \ n, the routine's answer, the right one, and C
  25 20 do  i .  i sum .  i i 1+ * 2/ .  carry @ . cr  loop ;

show
