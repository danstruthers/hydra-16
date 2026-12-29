' lights.bas - traffic lights, with a button for those on foot, in HyBASIC: what's next depends on where it is (a state)
'   0:/> basic /sd/0/sample/events/lights.bas
' F1 is the button, F10 ends it.  Each light's time is a TIMER's; the button is only noted (asked), and looked at when
' the light changes.  The main program does nothing but sleep
CONST GREEN = 1, YELLOW = 2, RED = 3
asked = 0: finished = 0: walks = 0
ON TIMER(2) GOSUB change
ON KEY(1) GOSUB button
ON KEY(10) GOSUB quit
KEY(1) ON: KEY(10) ON
state = GREEN: GOSUB show
TIMER ON
DO UNTIL finished: SLEEP: LOOP
PRINT "Crossed:"; walks
END

change:
    IF state = GREEN THEN
        IF asked THEN state = YELLOW: GOSUB show
    ELSEIF state = YELLOW THEN
        state = RED: GOSUB show
        SIGNAL "walk", "on"
    ELSE
        SIGNAL "walk", "off"
        state = GREEN: asked = 0: GOSUB show
    END IF
RETURN

button:
    IF asked = 0 THEN PRINT "  (wait)": asked = 1
    ON SIGNAL("walk") GOSUB walk
RETURN

walk:
    PRINT "  walk "; EVENT$
    IF EVENT$ = "on" THEN walks = walks + 1
RETURN

show:
    PRINT TIME$; " "; MID$("green yellowred   ", state * 6 - 5, 6)
RETURN

quit: finished = -1: RETURN
