\ square.fs - a square sprite, 16 dots each way: 2 100 80 7 make-square puts sprite 2
\ at 100 across and 80 down, in colour 7.  2 x y sprite-at moves it, and 2 sprite-off takes it away
lib video
create dots 256 allot                   \ Its picture: 256 dots, all one colour
create about 8 allot                    \ The eight bytes that say how to show it

: make-square ( n x y colour -- )
  dots 256 rot fill
  about 4 + !  about 2 + !              \ How far down, and how far across
  dup 256 * $3000 +  1 dots 256 vram!   \ The picture goes past the bitmap's
  dup 8 * $8980 +  about !              \ Where the picture is
  $500C about 6 + !                     \ In front of everything, and 16 dots each way
  about sprite! ;
