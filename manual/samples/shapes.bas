' shapes.bas - turtle pictures (they need a Vera X)
DIM SHARED X, Y, HEADING, INK
SCREEN 13 : CLS
X = 160 : Y = 120 : INK = 1       ' The turtle starts in the middle
FLOWER
END

' Walk forward, and draw a line
SUB FD (STEPS)
  X2 = X + STEPS * SIN(HEADING * PI / 180)
  Y2 = Y - STEPS * COS(HEADING * PI / 180)
  LINE (X, Y)-(X2, Y2), INK
  X = X2 : Y = Y2
END SUB

' Turn right, by a number of degrees
SUB RT (DEGREES)
  HEADING = (HEADING + DEGREES) MOD 360
END SUB

' A shape with that many sides, each that long
SUB POLYGON (SIZE, SIDES)
  FOR I = 1 TO SIDES
    FD SIZE
    RT 360 / SIDES
  NEXT I
END SUB

' 36 squares, each turned a little, each a new colour
SUB FLOWER
  FOR N = 1 TO 36
    INK = N MOD 15 + 1
    POLYGON 60, 4
    RT 10
  NEXT N
END SUB
