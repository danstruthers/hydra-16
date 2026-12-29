' snake.bas - a snake, in HyBASIC: the arrows turn it, the timer moves it; eat the stars, and hit nothing.  F10 ends it
'   0:/> basic /sd/0/sample/events/snake.bas
DEFINT A-Z
CONST W = 30, H = 14, MOST = 200
DIM x(MOST), y(MOST), used(W, H)
RANDOMIZE
CLS
FOR i = 0 TO W: LOCATE 1, i + 1: PRINT "#";: LOCATE H + 1, i + 1: PRINT "#";: NEXT
FOR i = 1 TO H: LOCATE i, 1: PRINT "#";: LOCATE i, W + 1: PRINT "#";: NEXT
size = 3: head = 3: dx = 1: dy = 0: over = 0: score = 0
FOR i = 1 TO 3: x(i) = 4 + i: y(i) = 7: used(x(i), y(i)) = 1: LOCATE 7, 4 + i: PRINT "O";: NEXT
GOSUB star
ON KEY(11) GOSUB up: ON KEY(14) GOSUB down: ON KEY(12) GOSUB left: ON KEY(13) GOSUB right: ON KEY(10) GOSUB quit
KEY(11) ON: KEY(14) ON: KEY(12) ON: KEY(13) ON: KEY(10) ON
ON TIMER(.15) GOSUB move: TIMER ON
DO UNTIL over: SLEEP: LOOP
LOCATE H + 3, 1: PRINT "The end.  Stars:"; score
END

up:    IF dy = 0 THEN dx = 0: dy = -1
RETURN
down:  IF dy = 0 THEN dx = 0: dy = 1
RETURN
left:  IF dx = 0 THEN dx = -1: dy = 0
RETURN
right: IF dx = 0 THEN dx = 1: dy = 0
RETURN
quit:  over = 1
RETURN

star:                                           ' somewhere free
    DO: sx = 2 + INT(RND * (W - 2)): sy = 2 + INT(RND * (H - 2)): LOOP WHILE used(sx, sy)
    LOCATE sy, sx: PRINT "*";
RETURN

move:                                           ' the head on, and the tail after it, unless it's just eaten
    nx = x(head) + dx: ny = y(head) + dy
    IF nx < 2 OR nx > W OR ny < 2 OR ny > H THEN over = 1: RETURN
    IF used(nx, ny) THEN over = 1: RETURN
    head = head + 1: IF head > MOST THEN head = 1
    x(head) = nx: y(head) = ny: used(nx, ny) = 1
    LOCATE ny, nx: PRINT "O";
    IF nx = sx AND ny = sy THEN
        score = score + 1: IF size < MOST - 1 THEN size = size + 1
        GOSUB star
    ELSE
        tail = head - size: IF tail < 1 THEN tail = tail + MOST
        LOCATE y(tail), x(tail): PRINT " ";
        used(x(tail), y(tail)) = 0
    END IF
RETURN
