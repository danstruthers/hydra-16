\ marks.fs - the average of some marks
create marks  7 , 9 , 4 , 8 , 10 ,
5 constant how-many

: mark ( i -- n ) cells marks + @ ;     \ One of them: the first is 0 mark
: total ( -- n ) 0  how-many 0 do i mark + loop ;
: average ( -- n ) total how-many / ;

: show ( -- ) ." The average is " average . cr ;

show
