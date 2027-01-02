\ box.fs - boxes of stars
: stars ( n -- ) 0 ?do [char] * emit loop ;     \ A row of them
: box ( rows cols -- )
  swap 0 ?do dup stars cr loop
  drop cr ;

3 5 box
2 10 box
