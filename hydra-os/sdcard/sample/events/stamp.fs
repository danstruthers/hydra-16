\ stamp.fs - a command's output, each line with the time it came, and how it ended
\   0:/> forth /sd/0/sample/events/stamp.fs
\ sh-open starts a command line and gives a file to read its output from; ev-ready is that file's event: what there is to
\ read is at ev-buf already.  A dot each half second shows that nothing else waits meanwhile
require events.fl
require shell.fl
require hydra.fl                                \ sys-ticks
variable out  variable job  variable fresh      \ fresh: at a line's start
variable t0
: ms-now ( -- ms ) sys-ticks 5 * ;              \ (it wraps, after 5.5 minutes: so take differences at once)
: stamp ( -- ) cr ms-now t0 @ - 0 <# # # # [char] . hold #s #> type ."  | " ;
: show ( c-addr u -- ) over + swap ?do
    i c@ dup 10 = if drop true fresh ! else fresh @ if stamp 0 fresh ! then emit then loop ;
: ended ( -- ) out @ close-file drop  job @ wait  cr ." ended, status " s" status" getenv dup 0= if 2drop s" 0" then type cr
  stop-events ;
: more ( file n -- ) nip dup 0= if drop ended else ev-buf swap show then ;
: dot ( -- ) [char] . emit ;

: watch ( c-addr u -- )                         \ the command line
  sh-open out ! job !  true fresh !  ms-now t0 !
  ['] more out @ ev-ready on-event
  ['] dot 500 every drop
  run-events ;
s" echo one; sleep 1; echo two; sleep 2; echo three" watch
bye
