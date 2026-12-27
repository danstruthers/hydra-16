' sing.bas - play frere.zsm in the background, and print its words in time:
' at #tempo 120, a bar of four beats takes 2 seconds
SHELL "play frere.zsm &"
FOR BAR = 1 TO 8
  READ L$
  PRINT L$
  SLEEP 2
NEXT
DATA "Frere Jacques,", "Frere Jacques,", "Dormez-vous?", "Dormez-vous?"
DATA "Sonnez les matines,", "Sonnez les matines,", "Ding, dang, dong.", "Ding, dang, dong."
