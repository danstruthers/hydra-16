; ****************************************************************************
; args.s - forth's arguments by themselves (/lib/forth/args.fl: lib args): argc ( -- n ) and arg ( n -- c-addr u ), as lib
; hydra has them (args.inc), for a script with little room for the rest of it

.include "forthlib.inc"

.code

.include "args.inc"
