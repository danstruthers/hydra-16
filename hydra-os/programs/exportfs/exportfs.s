; ****************************************************************************
; exportfs [-r root | -n settings] [file] - the task's namespace served as 9P2000 (docs/design/plans/9P.md), for the
; PC to mount: each T-message read from file (by default /dev/ser9p: the console's 9P line, the PC tool's bridge at its
; other end), done with the file calls, and its R-message written back, one at a time.  -r root: the tree served is
; root's (by default /), and an attach's aname a path in it: nothing a client sends reaches above it.  Plan 9's
; exportfs, small:
;   Tversion    9P2000 (another version: "unknown"); msize the client's, MSIZE at most (under MSIZE_MIN: an Rerror);
;               every fid forgotten (what they had open closed)
;   Tauth       an Rerror: authentication not required
;   Tattach     the fid at root (and aname in it)
;   Twalk       each name stat'ed (.. up, but not past root; one with a / or a 0 in it: not there), its qid; a walk
;               that stops answers the qids before (an Rerror if it's the first); the new fid only for a walk whole.
;               The fid itself mustn't be open
;   Topen       OPEN (OEXEC as OREAD, OTRUNC kept; ORCLOSE: removed as it's clunked); the console's raw line
;               (#c/ser: the 9P line's own bytes) isn't served
;   Tcreate     CREATE (DMDIR: a directory), the fid the new file's, open
;   Tread       SEEK (if the offset isn't where the last left it) and READ; a directory read as stat entries, whole,
;               from offset 0 or where the last read ended
;   Twrite      SEEK and WRITE
;   Tclunk      CLOSE (ORCLOSE: and REMOVE)
;   Tremove     REMOVE (the fid gone, whatever it answers)
;   Tstat       STAT (FSTAT, open) as a stat entry: the name the walk's (/ at root), the mode the record's (and a
;               directory's x wherever it has r: Linux searches it only so), uid, gid, muid hydra, the times
;               the Hydra's (seconds since 2000) as Unix's, the type its device letter, dev its instance; a qid's
;               path the record's, its device letter and its instance (bits 32-47)
;   Twstat      WSTAT (FWSTAT, open): the name (the fids under it follow), the mode, the length; the rest ignored
;   Tflush      answered at once (the messages are done one at a time, so there's nothing to flush)
; The errors as Unix's strings (Linux's 9P client knows them: a walk's "No such file or directory" is how it knows
; to create), or ERRSTR's; a message whose fields go past its end "Invalid argument".  NF fids at most; a path PATH_MAX
; characters at most (else "File name too long").  A read
; or write of an fd that fails ends it ("exportfs: file: why", code 1).
;
; -n settings: several places published, for readers, from a file of lines (words as rc's: quotes, # a comment):
;   bind new old           what new is now, seen at old
;   allow who right path   who (anyone, for now) may read, write or do nothing, from path down: the longest path counts
; What isn't bound isn't there, nor what starts with a dot; what has the right nothing neither, but as a directory on the
; way to what may be seen.  With no allow line that fits, it can be read and not written ("Permission denied", no w in its
; mode); written, but a bind's place and the directories on the way to it stay.  A mistake in the file: said, with its
; line's number, and nothing served.  The rights are right's to give, asked by seen (a walk, a listing, a stat), canwrite
; (an open, a wstat, a mode) and mustchange (a create, a remove, a rename).

.include "hydra.inc"
.include "hyx2.inc"
.include "macros.inc"

            HYX2_PROGRAM "exportfs", main

MSIZE           = 512           ; A message at most (the Hydra's line: 240, cons's P9_MAX)
MSIZE_MIN       = 240           ;   and at least (every answer fits: an Rwalk of 16 qids 217, an Rstat 104; cons's P9_MAX)
NF              = 48            ; Fids
SMAX            = 95            ; A stat entry at most (its name 31 characters: SR_NAME's)
MAXWELEM        = 16            ; A walk's names at most
FL_RCLOSE       = $01           ; A fid's flags: ORCLOSE ...
FL_DIR          = $02           ;   open, a directory
OPT_R           = $01           ; The options: -r ...
OPT_N           = $02           ;   -n
PUB             = $2B2F         ; -n's tree's root in this task's namespace: "/+"
PUBLEN          = 2
TEXT_MAX        = 2048          ; -n's settings file at most ...
WMAX            = 4             ;   a line's words ...
NT              = 32            ;   its bind and allow lines
K_NOTHING       = 0             ; A line's kind: an allow's right ...
K_READ          = 1
K_WRITE         = 2
K_BIND          = $80           ;   or a bind
ANYCASE         = <~$20         ; (cmask: letters the same in either case)
SR_NAMELEN      = 32            ; (A name's characters, and its 0)
QUOTE           = $27           ; '
T_VERSION       = 100           ; The messages (each R- the T- + 1)
R_VERSION       = 101
R_AUTH          = 103
R_ATTACH        = 105
R_ERROR         = 107
R_FLUSH9        = 109
R_WALK          = 111
R_OPEN9         = 113
R_CREATE9       = 115
R_READ9         = 117
R_WRITE9        = 119
R_CLUNK9        = 121
R_REMOVE9       = 123
R_STAT9         = 125
R_WSTAT9        = 127
P9_OTRUNC       = $10           ; Topen's mode: OTRUNC (as O_TRUNC) ...
P9_ORCLOSE      = $40           ;   ORCLOSE

.zeropage
arg:        .res        2                                   ; An argument
np:         .res        2                                   ; The message's next field
opp:        .res        2                                   ; The answer's next byte
sp:         .res        2                                   ; A string
fp:         .res        2                                   ; A fid's path
tp:         .res        2                                   ; (Scratch)
nptr:       .res        2                                   ; A string's characters
pa:         .res        2                                   ; Two paths, compared
pb:         .res        2

.bss
inb:        .res        MSIZE                               ; The T-message
outb:       .res        MSIZE                               ; Its answer
f_used:     .res        NF                                  ; The fids: <> 0 in use ...
f_fid0:     .res        NF                                  ;   the client's number (4 bytes) ...
f_fid1:     .res        NF
f_fid2:     .res        NF
f_fid3:     .res        NF
f_fd:       .res        NF                                  ;   its fd ($FF: not open) ...
f_flg:      .res        NF                                  ;   FL_* ...
f_off0:     .res        NF                                  ;   the offset its fd is at (4 bytes; a directory's:
f_off1:     .res        NF                                  ;   the 9P offset its next entry is at) ...
f_off2:     .res        NF
f_off3:     .res        NF
f_syn:      .res        NF                                  ;   a directory's next line of the table to list (-n) ...
f_path:     .res        NF * 128                            ;   and its path
root:       .res        PATH_MAX + 1                        ; The tree served
rootlen:    .res        1
wp:         .res        PATH_MAX + 1                        ; A path being made (a walk's)
wplen:      .res        1
opath:      .res        PATH_MAX + 1                        ; (A rename's: the old path ...
tpath:      .res        PATH_MAX + 1                        ;   and a fid's new one)
sr:         .res        SR_SIZE                             ; A stat record
chan:       .res        2                                   ; The file the messages come from
fd9:        .res        1                                   ;   its fd
msize:      .res        2
fidv:       .res        4                                   ; The message's fid ...
nfid:       .res        4                                   ;   and a walk's new one
slot:       .res        1                                   ; The fid's slot ...
nslot:      .res        1                                   ;   and the new one's
nw:         .res        1                                   ; A walk's names ...
nq:         .res        1                                   ;   and qids so far
len:        .res        2                                   ; A string's length
off:        .res        8                                   ; An offset asked
count:      .res        2                                   ; A count asked (or done)
left:       .res        2                                   ; A directory read's room
hmode:      .res        1                                   ; An open's mode, the Hydra's
perm3:      .res        1                                   ; A create's permissions' high byte (DMDIR)
wmode:      .res        4                                   ; A wstat's mode ...
wlen:       .res        8                                   ;   length
wmark:      .res        1                                   ;   and the file's DM_COMPRESS
chg:        .res        1                                   ;   <> 0: something to change
tmp:        .res        2
err:        .res        1                                   ; An error, for fatal
estart:     .res        2                                   ; (A directory read's entry: where it starts)
want:       .res        2                                   ; (readn's)
at:         .res        2
msg:        .res        32                                  ; (ERRSTR's)
opts:       .res        1                                   ; OPT_*
top:        .res        1                                   ; The stack's top, between messages
end:        .res        2                                   ; The message's end
wmask:      .res        1                                   ; A stat entry's mode's bits
why:        .res        2                                   ; A mistake (err 0) ...
line:       .res        1                                   ;   and its line (0: none) ...
num:        .res        4                                   ;   in digits
setf:       .res        2                                   ; -n's settings file's name ...
pub:        .res        1                                   ;   $80: it's done, and what's in it is what's served
text:       .res        TEXT_MAX + 1                        ;   what's in it ...
nwords:     .res        1                                   ;   a line's words * 2 ...
w:          .res        WMAX * 2                            ;   and where they are
nt:         .res        1                                   ; The table: how many lines ...
t_lo:       .res        NT                                  ;   each one's path (in text; the root's: nothing) ...
t_hi:       .res        NT
t_kind:     .res        NT                                  ;   K_* ...
t_line:     .res        NT                                  ;   and its number in the file
kind:       .res        1                                   ; (A kind looked for)
best:       .res        1                                   ; (right's: the longest path's kind ...
bestlen:    .res        1                                   ;   and its length + 1)
cmask:      .res        1                                   ; (within's: the bits that count)
way:        .res        1                                   ; seen's: only on the way to something

.code
; ****************************************************************************
main:
            MOVR        arg, r0
            LDR         chan, s_chan
            lda         #'/'                                ; The root: / unless -r
            sta         root
            stz         root + 1
            lda         #1
            sta         rootlen
@arg:
            lda         (arg)
            bne         :+
            jmp         @go
:
            cmp         #'-'
            bne         @file
            ldy         #1
            lda         (arg),Y
            tax
            iny
            lda         (arg),Y
            bne         @usage
            jsr         next
            lda         (arg)
            beq         @usage
            cpx         #'n'
            beq         @settings
            cpx         #'r'
            bne         @usage
            lda         #OPT_R
            tsb         opts
            ldy         #0                                  ; root: the next, its last / gone
:
            lda         (arg),Y
            sta         root,Y
            beq         :+
            iny
            cpy         #PATH_MAX + 1
            bne         :-
            bra         @usage
:
            sty         rootlen
            cpy         #2
            bcc         :+
            lda         root - 1,Y
            cmp         #'/'
            bne         :+
            lda         #0
            sta         root - 1,Y
            dec         rootlen
:
            jsr         next
            bra         @arg

@file:
            MOVR        chan, arg
            jsr         next
            bra         @arg

@settings:
            lda         #OPT_N
            tsb         opts
            MOVR        setf, arg
            jsr         next
            bra         @arg

@usage:
            LDR         r0, s_usage
            jsr         puts2
            LDR         r0, s_ustat                         ; (Its status usage, as the tools' is: toollib's)
            lda         #1
            jmp         EXITS

@go:
            tsx
            stx         top
            lda         opts
            cmp         #OPT_R | OPT_N                      ; (One or the other)
            beq         @usage
            cmp         #OPT_N
            bne         :+
            jsr         settings
:
            LDR         r0, root                            ; The root there?
            LDR         r1, sr
            jsr         STAT
            bcc         :+
            sta         err
            LDR         sp, root
            jmp         fatal
:
            MOVR        r0, chan
            lda         #O_RDWR
            jsr         OPEN
            bcc         :+
            sta         err
            MOVR        sp, chan
            jmp         fatal
:
            sta         fd9
            LDR         msize, MSIZE
            bit         pub
            bpl         loop
            lda         #1                                  ; (-n: from here on, nothing but the tree)
            jsr         nsdrop

; ---- Each message: its size, the rest, then what it asks
loop:
            ldx         top                                 ; (An Rerror may come from any depth of calls)
            txs
            LDR         r0, inb
            LDR         r1, 4
            jsr         readn
            bcs         @failed
            lda         inb + 2                             ; (7 bytes to MSIZE: else not a message of ours)
            ora         inb + 3
            bne         @bad
            lda         inb
            cmp         #7
            lda         inb + 1
            sbc         #0
            bcc         @bad
            lda         inb
            cmp         #<(MSIZE + 1)
            lda         inb + 1
            sbc         #>(MSIZE + 1)
            bcs         @bad
            LDR         r0, inb + 4
            sec
            lda         inb
            sbc         #4
            sta         r1
            lda         inb + 1
            sbc         #0
            sta         r1 + 1
            jsr         readn
            bcs         @failed
            LDR         np, inb + 7
            LDR         opp, outb + 7
            clc                                             ; (Its end: no field goes past it)
            lda         #<inb
            adc         inb
            sta         end
            lda         #>inb
            adc         inb + 1
            sta         end + 1
            lda         inb + 4                             ; T-messages: even, 100 to 126
            sec
            sbc         #T_VERSION
            bcc         @nosys
            lsr
            bcs         @nosys
            cmp         #(R_WSTAT9 - T_VERSION) / 2 + 1
            bcs         @nosys
            asl
            tax
            jmp         (t_vec,X)

@nosys:
            lda         #E_NOSYS
            jmp         rerr

@bad:
            lda         #E_INVAL
@failed:
            sta         err
            MOVR        sp, chan
            jmp         fatal

; Exactly r1 bytes (not 0) from fd9 into r0.  OUT: C = 0; or C = 1, .A = the error (E_EOF: the file's end)
readn:
            MOVR        at, r0
            MOVR        want, r1
@more:
            lda         want
            ora         want + 1
            beq         @done
            MOVR        r0, at
            MOVR        r1, want
            lda         fd9
            jsr         READ
            bcs         @out
            sta         tmp
            stx         tmp + 1
            ora         tmp + 1
            bne         :+
            lda         #E_EOF
            sec
@out:
            rts
:
            clc
            lda         at
            adc         tmp
            sta         at
            lda         at + 1
            adc         tmp + 1
            sta         at + 1
            sec
            lda         want
            sbc         tmp
            sta         want
            lda         want + 1
            sbc         tmp + 1
            sta         want + 1
            bra         @more
@done:
            clc
            rts

; The answer (its type .A, the T-message's tag, its fields to opp) written.  On to the next message
send:
            sta         outb + 4
            lda         inb + 5
            sta         outb + 5
            lda         inb + 6
            sta         outb + 6
            sec
            lda         opp
            sbc         #<outb
            sta         outb
            sta         r1
            lda         opp + 1
            sbc         #>outb
            sta         outb + 1
            sta         r1 + 1
            stz         outb + 2
            stz         outb + 3
            LDR         r0, outb
            lda         fd9
            jsr         WRITE
            bcs         :+
            jmp         loop
:
            sta         err
            MOVR        sp, chan

; "exportfs: name: why", or "exportfs: name: line N: why", on fd 2, and the end (code 1): the name at sp; the line
; line, if it isn't 0; why the error err, or the string at why if that's 0
fatal:
            LDR         r0, s_me
            jsr         puts2
            MOVR        r0, sp
            jsr         puts2
            LDR         r0, s_colon
            jsr         puts2
            lda         line
            beq         @why
            LDR         r0, s_line
            jsr         puts2
            lda         line                                ; (Its digits, from the last)
            ldx         #3
@digit:
            ldy         #$FF
            sec
:
            iny
            sbc         #10
            bcs         :-
            adc         #10 + '0'
            dex
            sta         num,X
            tya
            bne         @digit
            txa
            clc
            adc         #<num
            sta         r0
            lda         #>num
            adc         #0
            sta         r0 + 1
            jsr         puts2
            LDR         r0, s_colon
            jsr         puts2
@why:
            lda         err
            beq         @said
            LDR         r0, msg
            LDR         why, msg
            lda         err
            jsr         ERRSTR
@said:
            MOVR        r0, why
            jsr         puts2
            LDR         r0, s_nl
            jsr         puts2
            MOVR        r0, why
            lda         #1
            jmp         EXITS

; The string at r0 on fd 2
puts2:
            ldy         #0
:
            lda         (r0),Y
            beq         :+
            iny
            bne         :-
:
            sty         r1
            stz         r1 + 1
            lda         #2
            jmp         WRITE

; arg on to the next argument
next:
            lda         (arg)
            beq         :+
            inc         arg
            bne         next
            inc         arg + 1
            bra         next
:
            inc         arg
            bne         :+
            inc         arg + 1
:
            rts

; ---- An Rerror: the Hydra's error .A, as Unix's string (or ERRSTR's); or the string at sp (rerrs)
rerr:
            ldx         #0
@find:
            ldy         e_codes,X
            beq         @own
            cmp         e_codes,X
            beq         :+
            inx
            bra         @find
:
            txa
            asl
            tax
            lda         e_strs,X
            sta         sp
            lda         e_strs + 1,X
            sta         sp + 1
            bra         rerrs
@own:
            pha
            LDR         r0, msg
            pla
            jsr         ERRSTR
            LDR         sp, msg
rerrs:
            LDR         opp, outb + 7
            jsr         o_str
            lda         #R_ERROR
            jmp         send

rerr_nofid:
            LDR         sp, s_nofid
            bra         rerrs
rerr_inuse:
            LDR         sp, s_inuse
            bra         rerrs
rerr_open:
            LDR         sp, s_isopen
            bra         rerrs
rerr_inval:
            lda         #E_INVAL
            bra         rerr
denied:
            LDR         sp, s_denied
            bra         rerrs

; ****************************************************************************
; The messages
t_vec:      .word       t_version, t_auth, t_attach, t_nosys, t_flush, t_walk, t_open, t_create, t_read, t_write
            .word       t_clunk, t_remove, t_stat, t_wstat

t_nosys:
            lda         #E_NOSYS
            jmp         rerr

; Tversion msize[4] version[s]: Rversion msize[4] version[s]
t_version:
            jsr         closeall
            jsr         i_count                             ; msize: MSIZE_MIN to MSIZE
            LDR         msize, MSIZE
            lda         count
            cmp         #<MSIZE_MIN
            lda         count + 1
            sbc         #>MSIZE_MIN
            bcs         :+
            LDR         sp, s_small                         ; (Too small for every answer: Plan 9's lib9p's Rerror; the
            jmp         rerrs                               ;   msize as it was at the start: msize - 11 never wraps)
:
            lda         count
            cmp         #<MSIZE
            lda         count + 1
            sbc         #>MSIZE
            bcs         :+
            MOVR        msize, count
:
            lda         msize
            jsr         o_byte
            lda         msize + 1
            jsr         o_byte
            lda         #0
            jsr         o_byte
            jsr         o_byte
            LDR         sp, s_unknown                       ; 9P2000 (9P2000.L, .u: 9P2000 too), or unknown
            jsr         i_str
            lda         len
            cmp         #6
            lda         len + 1
            sbc         #0
            bcc         @say
            ldy         #5
:
            lda         (np),Y
            cmp         s_9p2000,Y
            bne         @say
            dey
            bpl         :-
            LDR         sp, s_9p2000
@say:
            jsr         o_str
            lda         #R_VERSION
            jmp         send

; Every fid forgotten, what they had open closed
closeall:
            ldx         #NF - 1
@fid:
            lda         f_used,X
            beq         :+
            lda         f_fd,X
            cmp         #$FF
            beq         :+
            phx
            jsr         CLOSE
            plx
:
            stz         f_used,X
            dex
            bpl         @fid
            rts

; Tauth afid[4] uname[s] aname[s]: none needed
t_auth:
            LDR         sp, s_noauth
            jmp         rerrs

; Tflush oldtag[2]: Rflush
t_flush:
            lda         #R_FLUSH9
            jmp         send

; Tattach fid[4] afid[4] uname[s] aname[s]: Rattach qid[13]
t_attach:
            jsr         getfid
            jsr         find
            bcs         :+
            jmp         rerr_inuse
:
            jsr         skip4                               ; (afid)
            jsr         i_str                               ; (uname)
            jsr         skipstr
            jsr         rootwp                              ; root, and aname in it: a path, so a name at a time
            jsr         i_str
            lda         len + 1
            bne         @long
            lda         len
            sta         left
@elem:
            MOVR        nptr, np
            stz         len
@char:
            lda         left
            beq         @step
            dec         left
            jsr         i_byte
            cmp         #'/'
            beq         @step
            inc         len
            bra         @char

@long:
            lda         #E_NAMETOOLONG
@failed:
            jmp         rerr

@step:
            lda         len                                 ; (An empty one: nothing)
            beq         :+
            jsr         step
            bcs         @failed
:
            lda         left
            bne         @elem
            jsr         stat_wp
            bcs         @failed
            jsr         newslot
            bcs         @failed
            jsr         take                                ; The fid: wp
            jsr         o_qid
            lda         #R_ATTACH
            jmp         send

; Twalk fid[4] newfid[4] nwname[2] wname[s] ...: Rwalk nwqid[2] qid[13] ...
t_walk:
            jsr         getshut
            ldx         #0                                  ; newfid
:
            jsr         i_byte
            sta         nfid,X
            inx
            cpx         #4
            bne         :-
            jsr         i_byte                              ; nwname: MAXWELEM at most
            sta         nw
            jsr         i_byte
            bne         @many
            lda         nw
            cmp         #MAXWELEM + 1
            bcc         :+
@many:
            LDR         sp, s_many
            jmp         rerrs
:
            ldx         #3                                  ; newfid the fid, or a new one
:
            lda         nfid,X
            cmp         fidv,X
            bne         @new
            dex
            bpl         :-
            lda         slot
            sta         nslot
            bra         @names
@new:
            ldx         #3
:
            lda         nfid,X
            sta         fidv,X
            dex
            bpl         :-
            jsr         find
            bcs         :+
            jmp         rerr_inuse
:
            jsr         newslot
            bcc         :+
            jmp         rerr
:
            stx         nslot
@names:
            ldx         slot                                ; From the fid's path
            jsr         fpath
            jsr         fp_wp
            LDR         opp, outb + 9                       ; (nwqid: below)
            stz         nq
@name:
            lda         nq
            cmp         nw
            beq         @whole
            jsr         i_str
            MOVR        nptr, np
            jsr         skipstr
            jsr         step
            bcs         @stop
            jsr         stat_wp
            bcs         @stop
            jsr         o_qid
            inc         nq
            bra         @name

@stop:                                                      ; A name not there: an Rerror if it's the first, else
            ldx         nq                                  ;   the qids before it (no new fid)
            bne         @qids
            jmp         rerr
@whole:
            ldx         nslot                               ; The new fid: where it got to
            jsr         take
@qids:
            lda         nq
            sta         outb + 7
            stz         outb + 8
            lda         #R_WALK
            jmp         send

; Topen fid[4] mode[1]: Ropen qid[13] iounit[4]
t_open:
            jsr         getshut
            jsr         fpath
            jsr         fp_wp
            jsr         i_byte
            jsr         omode
            and         #FL_RCLOSE                          ; (To be removed: as a remove)
            beq         :+
            jsr         mustchange
:
            lda         hmode                               ; (Any mode but a read alone: it's to be written)
            beq         :+
            jsr         mustwrite
:
            MOVR        r0, fp
            lda         hmode
            jsr         OPEN
            bcc         :+
            jmp         rerr
:
            jsr         opened
            lda         #R_OPEN9

; The qid (sr's) and an iounit of 0 (the msize's), answered .A
qid_io:
            pha
            jsr         o_qid
            lda         #0
            jsr         o_byte
            jsr         o_byte
            jsr         o_byte
            jsr         o_byte
            pla
            jmp         send

; Tcreate fid[4] name[s] perm[4] mode[1]: Rcreate qid[13] iounit[4]
t_create:
            jsr         getshut
            jsr         i_str
            MOVR        nptr, np
            jsr         skipstr
            jsr         skip2                               ; perm: its high byte (DMDIR)
            jsr         i_byte
            jsr         i_byte
            sta         perm3
            jsr         i_byte                              ; mode
            jsr         omode
            jsr         newname
            ldx         slot
            jsr         fpath
            jsr         fp_wp
            jsr         app
            bcc         :+
            jmp         rerr
:
            jsr         mustchange
            LDR         r0, wp
            ldx         #0
            bit         perm3
            bpl         :+
            ldx         #DM_DIR
:
            lda         hmode
            jsr         CREATE
            bcc         :++
            bit         pub                                 ; (-n: in an empty directory of the kernel's)
            bpl         :+
            cmp         #E_NOSYS
            bne         :+
            jmp         denied
:
            jmp         rerr
:
            pha
            ldx         slot                                ; The fid: the new file's
            jsr         fpath
            jsr         wp_fp
            pla
            jsr         opened
            lda         #R_CREATE9
            jmp         qid_io

; Topen's and Tcreate's mode .A as the Hydra's (hmode: OEXEC as OREAD, OTRUNC kept), and ORCLOSE (the fid's flag).
; OUT: .A = the fid's flags
omode:
            pha
            and         #3
            cmp         #3
            bne         :+
            lda         #O_READ
:
            sta         hmode
            pla
            pha
            and         #P9_OTRUNC
            ora         hmode
            sta         hmode
            ldx         slot
            pla
            and         #P9_ORCLOSE
            beq         :+
            lda         #FL_RCLOSE
:
            sta         f_flg,X
            rts

; The fid (slot) open on fd .A: its offset 0, its stat record in sr, a directory's flag; the console's raw line
; (#c's ser) closed again (an Rerror: busy), as reading it would take the line from cons, the 9P frames with it
opened:
            ldx         slot
            sta         f_fd,X
            stz         f_off0,X
            stz         f_off1,X
            stz         f_off2,X
            stz         f_off3,X
            stz         f_syn,X
            LDR         r0, sr
            lda         f_fd,X
            jsr         FSTAT
            bcs         @close
            lda         sr + SR_DEV
            cmp         #'c'
            bne         @kind
            ldy         #3
:
            lda         sr + SR_NAME,Y
            cmp         s_ser,Y
            bne         @kind
            dey
            bpl         :-
            lda         #E_BUSY
@close:
            sta         err
            ldx         slot
            lda         f_fd,X
            jsr         CLOSE
            ldx         slot
            lda         #$FF
            sta         f_fd,X
            pla                                             ; (Not back to the message: its Rerror)
            pla
            lda         err
            jmp         rerr
@kind:
            lda         sr + SR_QTYPE
            bpl         :+
            ldx         slot
            lda         f_flg,X
            ora         #FL_DIR
            sta         f_flg,X
:
            rts

; Tread fid[4] offset[8] count[4]: Rread count[4] data[count]
t_read:
            jsr         getopen
            jsr         i_off
            jsr         i_count
            sec                                             ; count: msize - 11 at most
            lda         msize
            sbc         #11
            tax
            lda         msize + 1
            sbc         #0
            cpx         count
            sbc         count + 1
            bcs         :+
            sec
            lda         msize
            sbc         #11
            sta         count
            lda         msize + 1
            sbc         #0
            sta         count + 1
:
            LDR         opp, outb + 11
            ldx         slot
            lda         f_flg,X
            and         #FL_DIR
            beq         :+
            jmp         r_dir
:
            jsr         far                                 ; (Past 2^31: nothing there)
            beq         :+
            stz         count
            stz         count + 1
            bra         @done
:
            jsr         seekto
            bcc         :+
            jmp         rerr
:
            LDR         r0, outb + 11
            MOVR        r1, count
            ldx         slot
            lda         f_fd,X
            jsr         READ
            bcc         :+
            jmp         rerr
:
            sta         count
            stx         count + 1
            jsr         addoff
            clc
            lda         opp
            adc         count
            sta         opp
            lda         opp + 1
            adc         count + 1
            sta         opp + 1
@done:
            jmp         r_count

; A directory's: stat entries, whole, as many as fit (SMAX room for each), from the start (offset 0) or from where
; the last read ended (else an Rerror)
r_dir:
            jsr         far
            beq         :+
            jmp         rerr_inval
:
            lda         off
            ora         off + 1
            ora         off + 2
            ora         off + 3
            bne         @on
            ldx         slot                                ; From the start: there already?
            lda         f_off0,X
            ora         f_off1,X
            ora         f_off2,X
            ora         f_off3,X
            beq         @room
            stz         r0
            stz         r0 + 1
            stz         r1
            stz         r1 + 1
            lda         f_fd,X
            ldx         #0
            jsr         SEEK
            bcc         :+
            jmp         rerr
:
            ldx         slot
            stz         f_off0,X
            stz         f_off1,X
            stz         f_off2,X
            stz         f_off3,X
            stz         f_syn,X
            bra         @room
@on:
            ldx         slot
            lda         off
            cmp         f_off0,X
            bne         @inval
            lda         off + 1
            cmp         f_off1,X
            bne         @inval
            lda         off + 2
            cmp         f_off2,X
            bne         @inval
            lda         off + 3
            cmp         f_off3,X
            beq         @room
@inval:
            jmp         rerr_inval
@room:
            lda         count + 1                           ; (Room for one at least)
            bne         :+
            lda         count
            cmp         #SMAX
            bcc         @inval
:
            MOVR        left, count
@entry:
            lda         left + 1
            bne         :+
            lda         left
            cmp         #SMAX
            bcc         @end
:
            jsr         dirnext
            bcc         :+
            beq         @end
            jmp         rerr
:
            MOVR        estart, opp
            jsr         o_stat
            sec
            lda         opp
            sbc         estart
            sta         tmp
            sec
            lda         left
            sbc         tmp
            sta         left
            lda         left + 1
            sbc         #0
            sta         left + 1
            bra         @entry
@end:
            sec                                             ; Its count: what's been packed
            lda         opp
            sbc         #<(outb + 11)
            sta         count
            lda         opp + 1
            sbc         #>(outb + 11)
            sta         count + 1
            lda         count
            ldx         count + 1
            jsr         addoff

; Rread's count (count), and it's answered
r_count:
            lda         count
            sta         outb + 7
            lda         count + 1
            sta         outb + 8
            stz         outb + 9
            stz         outb + 10
            lda         #R_READ9
            jmp         send

; Twrite fid[4] offset[8] count[4] data[count]: Rwrite count[4]
t_write:
            jsr         getopen
            jsr         i_off
            jsr         i_count
            sec                                             ; (No more than the message has)
            lda         inb
            sbc         #23
            tax
            lda         inb + 1
            sbc         #0
            cpx         count
            sbc         count + 1
            bcs         :+
            jmp         rerr_inval
:
            ldx         slot
            lda         f_flg,X
            and         #FL_DIR
            beq         :+
            lda         #E_ISDIR
            jmp         rerr
:
            jsr         far
            beq         :+
            lda         #E_TOOBIG
            jmp         rerr
:
            jsr         seekto
            bcc         :+
            jmp         rerr
:
            MOVR        r0, np
            MOVR        r1, count
            ldx         slot
            lda         f_fd,X
            jsr         WRITE
            bcc         :+
            jmp         rerr
:
            sta         count
            stx         count + 1
            jsr         addoff
            lda         count
            jsr         o_byte
            lda         count + 1
            jsr         o_byte
            lda         #0
            jsr         o_byte
            jsr         o_byte
            lda         #R_WRITE9
            jmp         send

; Tclunk fid[4]: Rclunk (ORCLOSE: removed), or the Rerror of something written to it lost (the fid gone as well)
t_clunk:
            jsr         getf
            stz         f_used,X
            lda         f_fd,X                              ; (ORCLOSE is an open file's: not one whose open failed)
            cmp         #$FF
            beq         :++
            jsr         fclose
            ldx         slot
            bcc         :+                                  ; (Something written to it was lost)
            jmp         rerr
:
            lda         f_flg,X
            and         #FL_RCLOSE
            beq         :+
            jsr         fpath
            MOVR        r0, fp
            jsr         REMOVE
:
            lda         #R_CLUNK9
            jmp         send

; Tremove fid[4]: Rremove (the fid gone, whatever REMOVE says)
t_remove:
            jsr         getf
            stz         f_used,X
            jsr         fclose
            ldx         slot
            jsr         fpath
            jsr         fp_wp
            jsr         mustchange
            MOVR        r0, fp
            jsr         REMOVE
            bcc         :+
            jmp         rerr
:
            lda         #R_REMOVE9
            jmp         send

; The fid's fd (slot's) closed, if it's open.  OUT: C, .A: CLOSE's
fclose:
            ldx         slot
            lda         f_fd,X
            cmp         #$FF
            clc
            beq         :+
            jsr         CLOSE
            ldx         slot
            stz         f_fd,X                              ; ($FF; keeps C and .A)
            dec         f_fd,X
:
            rts

; Tstat fid[4]: Rstat n[2] stat[n]
t_stat:
            jsr         getf
            jsr         fstat
            bcc         :+
            jmp         rerr
:
            ldx         slot                                ; Its name: the path's last (/ at the root)
            jsr         fpath
            jsr         fp_wp
            jsr         lastname
            LDR         opp, outb + 9
            jsr         o_stat
            sec
            lda         opp
            sbc         #<(outb + 9)
            sta         outb + 7
            lda         opp + 1
            sbc         #>(outb + 9)
            sta         outb + 8
            lda         #R_STAT9
            jmp         send

; The fid's (slot's) stat record in sr: FSTAT, if it's open, else STAT.  OUT: C = 1, .A = the error
fstat:
            ldx         slot
            lda         f_fd,X
            cmp         #$FF
            beq         :+
            pha
            LDR         r0, sr
            pla
            jmp         FSTAT
:
            jsr         fpath
            MOVR        r0, fp
            LDR         r1, sr
            jmp         STAT

; Twstat fid[4] n[2] stat[n]: Rwstat.  The name (in its directory), the mode, the length; a stat that changes none
; of them (the times alone: a touch) answered as it is
t_wstat:
            jsr         getf
            jsr         fpath
            jsr         fp_wp
            jsr         mustwrite
            clc                                             ; Past n[2] and its size[2], type[2], dev[4], qid[13]
            lda         np
            adc         #2 + 2 + 2 + 4 + 13
            sta         np
            bcc         :+
            inc         np + 1
:
            ldx         #0                                  ; mode[4]
:
            jsr         i_byte
            sta         wmode,X
            inx
            cpx         #4
            bne         :-
            jsr         skip4                               ; atime[4], mtime[4]
            jsr         skip4
            ldx         #0                                  ; length[8]
:
            jsr         i_byte
            sta         wlen,X
            inx
            cpx         #8
            bne         :-
            jsr         i_str                               ; name[s]
            MOVR        nptr, np
            ldx         slot                                ; (A directory's mark is in its mode, and 9P hasn't it: kept)
            lda         f_fd,X
            cmp         #$FF
            beq         :+
            pha
            LDR         r0, sr
            pla
            jsr         FSTAT
            bra         :++
:
            MOVR        r0, fp
            LDR         r1, sr
            jsr         STAT
:
            lda         #0
            bcs         :+
            lda         sr + SR_MODE + 1
            and         #DM_COMPRESS
:
            sta         wmark
            ldx         #SR_SIZE - 1                        ; The record: all $FF, the name empty (all left as
            lda         #$FF                                ;   they are) ...
:
            sta         sr,X
            dex
            bpl         :-
            stz         sr + SR_NAME
            stz         chg
            lda         wmode                               ; the mode?
            and         wmode + 1
            and         wmode + 2
            and         wmode + 3
            cmp         #$FF
            beq         @len
            lda         wmode
            sta         sr + SR_MODE
            lda         wmode + 1
            and         #1
            sta         tmp
            lda         wmode + 3
            and         #DM_DIR | DM_APPEND
            ora         tmp
            ora         wmark
            sta         sr + SR_MODE + 1
            inc         chg
@len:
            lda         #$FF                                ; the length?
            ldx         #7
:
            and         wlen,X
            dex
            bpl         :-
            cmp         #$FF
            beq         @name
            lda         wlen + 4
            ora         wlen + 5
            ora         wlen + 6
            ora         wlen + 7
            beq         :+
            lda         #E_TOOBIG
            jmp         rerr
:
            ldx         #3
:
            lda         wlen,X
            sta         sr + SR_LENGTH,X
            dex
            bpl         :-
            inc         chg
            bra         @name
@long:
            lda         #E_NAMETOOLONG
            jmp         rerr
@name:
            lda         len                                 ; the name? (31 characters at most, no /; its new path
            ora         len + 1                             ;   made first, in wp)
            beq         @do
            lda         len + 1
            bne         @long
            lda         len
            cmp         #32
            bcs         @long
            jsr         newname
            ldy         len
            lda         #0
:
            sta         sr + SR_NAME,Y
            dey
            bmi         :+
            lda         (nptr),Y
            bra         :-
:
            jsr         mustchange                          ; (Not the root)
            lda         #ANYCASE                            ; (Nor a directory an allow's path is in: what's there would
            sta         cmask                               ;   have the rights of its new path)
            lda         #K_NOTHING
            jsr         onway
            ldy         #$FF
            sty         cmask
            bcs         :+
            jmp         denied
:
            ldx         wplen                               ; (The old path, for the fids under it)
:
            lda         wp,X
            sta         opath,X
            dex
            bpl         :-
            jsr         up
            jsr         app
            bcs         @long
            jsr         mustchange
            lda         #2
            sta         chg
@do:
            lda         chg
            bne         :+
            lda         #R_WSTAT9                           ; (Nothing to change)
            jmp         send
:
            ldx         slot
            lda         f_fd,X
            cmp         #$FF
            beq         @path
            pha
            LDR         r0, sr
            pla
            jsr         FWSTAT
            bra         @done
@path:
            MOVR        r0, fp
            LDR         r1, sr
            jsr         WSTAT
@done:
            bcc         :+
            jmp         rerr
:
            lda         chg                                 ; Renamed: the fids follow
            cmp         #2
            bne         :+
            jsr         renamed
:
            lda         #R_WSTAT9
            jmp         send

; The fids at opath, or under it, now at wp (those whose new path would be too long left as they were)
renamed:
            ldx         #NF - 1
@fid:
            lda         f_used,X
            beq         @next
            jsr         fpath
            ldy         #0                                  ; opath its start?
:
            lda         opath,Y
            beq         :+
            cmp         (fp),Y
            bne         @next
            iny
            bra         :-
:
            lda         (fp),Y                              ; (Then its end, or a /)
            beq         :+
            cmp         #'/'
            bne         @next
:
            phx                                             ; tpath: wp, then the rest
            sty         tmp
            ldx         #0
:
            lda         wp,X
            beq         :+
            sta         tpath,X
            inx
            bra         :-
:
            ldy         tmp
:
            lda         (fp),Y
            sta         tpath,X
            beq         :+
            inx
            iny
            cpx         #PATH_MAX + 1
            bcc         :-
            plx                                             ; (Too long)
            bra         @next
:
            ldy         #0                                  ; The fid's path: tpath
:
            lda         tpath,Y
            sta         (fp),Y
            beq         :+
            iny
            bra         :-
:
            plx
@next:
            dex
            bpl         @fid
            rts

; ****************************************************************************
; The fids

; fidv = the message's fid (4 bytes)
getfid:
            ldx         #0
:
            jsr         i_byte
            sta         fidv,X
            inx
            cpx         #4
            bne         :-
            rts

; The message's fid's slot (slot, .X): any fid's (getf), one that isn't open (getshut), or one that is (getopen); or
; its Rerror, not back here
getf:
            jsr         getfid
            jsr         find
            bcs         @none
            stx         slot
            rts
@none:
            jmp         rerr_nofid

getshut:
            jsr         getf
            lda         f_fd,X
            cmp         #$FF
            bne         :+
            rts
:
            jmp         rerr_open

getopen:
            jsr         getf
            lda         f_fd,X
            cmp         #$FF
            beq         :+
            rts
:
            LDR         sp, s_notopen
            jmp         rerrs

; The fid fidv's slot.  OUT: C = 0, .X = it; C = 1 none
find:
            ldx         #NF - 1
@slot:
            lda         f_used,X
            beq         @next
            lda         f_fid0,X
            cmp         fidv
            bne         @next
            lda         f_fid1,X
            cmp         fidv + 1
            bne         @next
            lda         f_fid2,X
            cmp         fidv + 2
            bne         @next
            lda         f_fid3,X
            cmp         fidv + 3
            bne         @next
            clc
            rts
@next:
            dex
            bpl         @slot
            sec
            rts

; A slot free.  OUT: C = 0, .X = it; C = 1, .A = E_MFILE none
newslot:
            ldx         #NF - 1
:
            lda         f_used,X
            beq         :+
            dex
            bpl         :-
            lda         #E_MFILE
            sec
            rts
:
            clc
            rts

; Slot .X the fid fidv's, at wp, not open
take:
            lda         #1
            sta         f_used,X
            lda         fidv
            sta         f_fid0,X
            lda         fidv + 1
            sta         f_fid1,X
            lda         fidv + 2
            sta         f_fid2,X
            lda         fidv + 3
            sta         f_fid3,X
            lda         #$FF
            sta         f_fd,X
            stz         f_flg,X
            jsr         fpath

; fp's path = wp.  Keeps .X
wp_fp:
            ldy         #0
:
            lda         wp,Y
            sta         (fp),Y
            beq         :+
            iny
            bra         :-
:
            rts

; fp = slot .X's path.  Keeps .X
fpath:
.assert     PATH_MAX + 1 = 128, error, "f_path: 128 bytes each"
            stz         fp
            txa
            lsr
            ror         fp
            sta         fp + 1
            clc
            lda         fp
            adc         #<f_path
            sta         fp
            lda         fp + 1
            adc         #>f_path
            sta         fp + 1
            rts

; wp = fp's path, wplen its length.  Keeps .X
fp_wp:
            ldy         #0
:
            lda         (fp),Y
            sta         wp,Y
            beq         :+
            iny
            bra         :-
:
            sty         wplen
            rts

; wp = the root
rootwp:
            ldx         #0
:
            lda         root,X
            sta         wp,X
            beq         :+
            inx
            bra         :-
:
            stx         wplen
            rts

; Is wp the root?  OUT: Z = 1 it is
isroot:
            lda         wplen
            cmp         rootlen
            bne         @done
            ldx         wplen
:
            lda         wp,X
            cmp         root,X
            bne         @done
            dex
            bpl         :-
            lda         #0                                  ; (Z = 1)
@done:
            rts

; wp up one (its last name gone; "/" at the top)
up:
            ldx         wplen
:
            dex
            beq         @top
            bmi         @top
            lda         wp,X
            cmp         #'/'
            bne         :-
            stz         wp,X
            stx         wplen
            rts
@top:
            lda         #'/'
            sta         wp
            stz         wp + 1
            lda         #1
            sta         wplen
            rts

; wp on by the name at nptr (len characters): . (here), .. (up, but not past the root), or another in it (app).
; OUT: as app's
step:
            lda         len + 1
            bne         app
            lda         (nptr)
            cmp         #'.'
            bne         app
            lda         len
            cmp         #1
            beq         @done
            cmp         #2
            bne         app
            ldy         #1
            lda         (nptr),Y
            cmp         #'.'
            bne         app
            jsr         isroot
            beq         @done
            jsr         up
@done:
            clc
            rts

; wp, then a / and the name at nptr (len characters).  OUT: C = 1 (wp as it was), .A = E_NAMETOOLONG; or E_NOENT, a name
; no file has: an empty one, one with a / or a 0 in it (it would be another path: ../../x), or (-n) one that starts with
; a dot
app:
            lda         len + 1
            bne         @long
            lda         len
            beq         @none
            bit         pub
            bpl         :+
            lda         (nptr)
            cmp         #'.'
            beq         @none
:
            ldx         wplen
            cpx         #1                                  ; (No / after "/")
            bne         :+
            lda         wp
            cmp         #'/'
            beq         @name
:
            lda         #'/'
            sta         wp,X
            inx
@name:
            txa
            clc
            adc         len
            bcs         @long
            cmp         #PATH_MAX + 1
            bcs         @long
            ldy         #0
:
            cpy         len
            beq         :+
            lda         (nptr),Y
            beq         @none
            cmp         #'/'
            beq         @none
            sta         wp,X
            inx
            iny
            bra         :-
:
            stz         wp,X
            stx         wplen
            clc
            rts
@none:
            lda         #E_NOENT
            bra         :+
@long:
            lda         #E_NAMETOOLONG
:
            ldx         wplen
            stz         wp,X
            sec
            rts

; The name at nptr (len characters), a new file's: or its Rerror, not back here: an empty one, . and .., one with a / or
; a control character in it; (-n) one that starts with a dot
newname:
            lda         len + 1                             ; (Too long: app's)
            bne         @ok
            ldy         len
            beq         @inval
            lda         (nptr)
            cmp         #'.'
            bne         @char
            cpy         #1
            beq         @inval
            cpy         #2
            bne         :+
            dey
            lda         (nptr),Y
            iny
            cmp         #'.'
            beq         @inval
:
            bit         pub
            bmi         @denied
@char:
            dey
            bmi         @ok
            lda         (nptr),Y
            cmp         #' '
            bcc         @inval
            cmp         #'/'
            beq         @inval
            cmp         #$7F
            bne         @char
@inval:
            jmp         rerr_inval
@denied:
            jmp         denied
@ok:
            rts

; sp = wp's last name ("/" at the root)
lastname:
            jsr         isroot
            bne         :+
            LDR         sp, s_slash
            rts
:
            ldx         wplen
:
            dex
            bmi         :+
            lda         wp,X
            cmp         #'/'
            bne         :-
:
            inx
            txa
            clc
            adc         #<wp
            sta         sp
            lda         #>wp
            adc         #0
            sta         sp + 1
            rts

; sr = wp's stat record, if it may be seen.  OUT: C = 1, .A = the error (E_NOENT: it mayn't)
stat_wp:
            jsr         seen
            bcs         noent
stat_raw:
            LDR         r0, wp
            LDR         r1, sr
            jsr         STAT
            bcs         waydone
; (seen found it only on the way to something: then it's there if it's a directory)
waydir:
            lda         way
            beq         :+
            lda         sr + SR_QTYPE
            bpl         noent
:
            clc
waydone:
            rts
noent:
            lda         #E_NOENT
            sec
            rts

; Seek the fid's fd (slot's) to off, if it isn't there.  OUT: C = 1, .A = the error
seekto:
            ldx         slot
            lda         off
            cmp         f_off0,X
            bne         @seek
            lda         off + 1
            cmp         f_off1,X
            bne         @seek
            lda         off + 2
            cmp         f_off2,X
            bne         @seek
            lda         off + 3
            cmp         f_off3,X
            bne         @seek
            clc
            rts
@seek:
            lda         off
            sta         r0
            lda         off + 1
            sta         r0 + 1
            lda         off + 2
            sta         r1
            lda         off + 3
            sta         r1 + 1
            lda         f_fd,X
            ldx         #0
            jsr         SEEK
            bcs         :+
            ldx         slot
            lda         off
            sta         f_off0,X
            lda         off + 1
            sta         f_off1,X
            lda         off + 2
            sta         f_off2,X
            lda         off + 3
            sta         f_off3,X
            clc
:
            rts

; The fid's offset (slot's) on by .A/.X
addoff:
            sta         tmp
            stx         tmp + 1
            ldx         slot
            clc
            lda         f_off0,X
            adc         tmp
            sta         f_off0,X
            lda         f_off1,X
            adc         tmp + 1
            sta         f_off1,X
            lda         f_off2,X
            adc         #0
            sta         f_off2,X
            lda         f_off3,X
            adc         #0
            sta         f_off3,X
            rts

; Is off past 2^31 (not a Hydra file's)?  OUT: Z = 0 it is
far:
            lda         off + 3
            and         #$80
            ora         off + 4
            ora         off + 5
            ora         off + 6
            ora         off + 7
            rts

; ****************************************************************************
; The message's fields (np), and the answer's (opp)

; .A = the next byte (N, Z: its).  Past the message's end: an Rerror, not back here.  Keeps .X, .Y
i_byte:
            lda         np
            cmp         end
            lda         np + 1
            sbc         end + 1
            bcs         i_bad
            lda         (np)
            inc         np
            bne         :+
            inc         np + 1
:
            ora         #0
            rts
i_bad:
            jmp         rerr_inval

skip4:
            jsr         skip2
skip2:
            jsr         i_byte
            jmp         i_byte

; len = a string's length (np then at its characters: all in the message, or an Rerror, not back here)
i_str:
            jsr         i_byte
            sta         len
            jsr         i_byte
            sta         len + 1
            sec                                             ; (What's left of the message)
            lda         end
            sbc         np
            tax
            lda         end + 1
            sbc         np + 1
            cpx         len
            sbc         len + 1
            bcc         i_bad
            rts

; np past the string's characters (len of them)
skipstr:
            clc
            lda         np
            adc         len
            sta         np
            lda         np + 1
            adc         len + 1
            sta         np + 1
            rts

; off = offset[8]
i_off:
            ldx         #0
:
            jsr         i_byte
            sta         off,X
            inx
            cpx         #8
            bne         :-
            rts

; count = count[4] ($FFFF at most)
i_count:
            jsr         i_byte
            sta         count
            jsr         i_byte
            sta         count + 1
            jsr         i_byte
            sta         tmp
            jsr         i_byte
            ora         tmp
            beq         :+
            lda         #$FF
            sta         count
            sta         count + 1
:
            rts

; .A to the answer.  Keeps .A, .X, .Y, C
o_byte:
            sta         (opp)
            inc         opp
            bne         :+
            inc         opp + 1
:
            rts

; The string at sp (zero-terminated) to the answer: its length[2], its characters
o_str:
            ldy         #0
:
            lda         (sp),Y
            beq         :+
            iny
            bne         :-
:
            tya
            jsr         o_byte
            lda         #0
            jsr         o_byte
            ldy         #0
:
            lda         (sp),Y
            beq         :+
            jsr         o_byte
            iny
            bne         :-
:
            rts

; sr's qid[13] (wp's): its type (QTDIR, QTAPPEND), version, path (the record's, its device letter and instance)
o_qid:
            jsr         wayqid
            lda         sr + SR_MODE + 1
            and         #DM_APPEND
            sta         tmp
            lda         sr + SR_QTYPE
            and         #QT_DIR
            ora         tmp
            jsr         o_byte
            lda         sr + SR_QVERS
            jsr         o_byte
            lda         #0
            jsr         o_byte
            jsr         o_byte
            jsr         o_byte
            ldx         #0
:
            lda         sr + SR_QPATH,X
            jsr         o_byte
            inx
            cpx         #4
            bne         :-
            lda         sr + SR_DEV
            jsr         o_byte
            lda         sr + SR_INST
            jsr         o_byte
            lda         #0
            jsr         o_byte
            jmp         o_byte

; sr, wp's record, as a stat entry (its name the string at sp): size[2] type[2] dev[4] qid[13] mode[4] atime[4] mtime[4]
; length[8] name[s] uid[s] gid[s] muid[s]
o_stat:
            MOVR        tp, opp                             ; (Its size: at the end)
            jsr         canwrite                            ; (Its mode's w bits: none, if it can't be written)
            lda         #$FF
            bcc         :+
            lda         #<~$92
:
            sta         wmask
            lda         #0
            jsr         o_byte
            jsr         o_byte
            lda         sr + SR_DEV                         ; type: the device letter; dev: its instance
            jsr         o_byte
            lda         #0
            jsr         o_byte
            lda         sr + SR_INST
            jsr         o_byte
            lda         #0
            jsr         o_byte
            jsr         o_byte
            jsr         o_byte
            jsr         o_qid
            jsr         dirx                                ; mode: the permissions (a directory's x wherever it's r),
            ora         sr + SR_MODE                        ;   DMDIR, DMAPPEND
            and         wmask
            jsr         o_byte
            lda         sr + SR_MODE + 1
            and         #1
            jsr         o_byte
            lda         #0
            jsr         o_byte
            lda         sr + SR_MODE + 1
            and         #DM_DIR | DM_APPEND
            sta         tmp
            lda         sr + SR_QTYPE
            and         #QT_DIR
            ora         tmp
            jsr         o_byte
            jsr         o_time                              ; atime, mtime
            jsr         o_time
            ldx         #0                                  ; length
:
            lda         sr + SR_LENGTH,X
            jsr         o_byte
            inx
            cpx         #4
            bne         :-
            lda         #0
            jsr         o_byte
            jsr         o_byte
            jsr         o_byte
            jsr         o_byte
            jsr         o_str                               ; name, uid, gid, muid
            LDR         sp, s_hydra
            jsr         o_str
            jsr         o_str
            jsr         o_str
            sec                                             ; Its size: what follows it
            lda         opp
            sbc         tp
            tax
            lda         opp + 1
            sbc         tp + 1
            pha
            txa
            sec
            sbc         #2
            sta         (tp)
            pla
            sbc         #0
            ldy         #1
            sta         (tp),Y
            rts

; A directory's x bits wherever it has r (a 9P client, Linux's, searches a directory only with x: the Hydra's servers
; check r alone): .A the bits for the mode's low byte (owner, group, other: $40, $08, $01), 0 for a file
dirx:
            lda         sr + SR_QTYPE
            and         #QT_DIR
            bne         :+
            lda         sr + SR_MODE + 1
            and         #DM_DIR
            beq         @no
:
            lda         sr + SR_MODE + 1
            lsr                                             ; (The owner's r, bit 8, into C)
            lda         sr + SR_MODE
            and         #$24                                ; (The group's r and the others': bits 5 and 2)
            ror                                             ; (C, 5, 2 to 7, 4, 1)
            lsr                                             ; (To 6, 3, 0: x)
@no:
            rts

; sr's time as Unix's (seconds since 1970: 946684800 more than the Hydra's, since 2000)
o_time:
            clc
            lda         sr + SR_MTIME
            adc         #$80
            jsr         o_byte
            lda         sr + SR_MTIME + 1
            adc         #$43
            jsr         o_byte
            lda         sr + SR_MTIME + 2
            adc         #$6D
            jsr         o_byte
            lda         sr + SR_MTIME + 3
            adc         #$38
            jmp         o_byte

; ****************************************************************************
; What's published (-n): the settings file's lines, and the tree they make.  The tree is binds in this task's own
; namespace, under PUB (its root).  A bind's mount point needn't be there, so what's made for the directories on the way
; to one is a bind too, of an empty directory of the kernel's: nothing's made on a disk, and nothing's left when this ends

; The settings file (setf) read, and done a line at a time: the tree bound, its root in root, and who may do what in the
; table (t_*).  A mistake: said, with its line's number, and the end (code 1)
settings:
            LDR         root, PUB                           ; (Its two characters, and a 0)
            lda         #PUBLEN
            sta         rootlen
            lda         #$FF
            sta         cmask
            lda         #0                                  ; (What the shell has under PUB, if anything)
            jsr         nsdrop
            MOVR        r0, setf
            lda         #O_READ
            jsr         OPEN
            bcs         @error
            sta         fd9
            LDR         r0, text                            ; All of it: its end at at
            LDR         r1, TEXT_MAX + 1
            jsr         readn
            bcc         @big
            cmp         #E_EOF
            bne         @error
            lda         fd9
            jsr         CLOSE
            LDR         np, text
@line:
            lda         np
            cmp         at
            lda         np + 1
            sbc         at + 1
            bcs         @ways
            lda         line
            inc         a
            beq         @many
            sta         line
            jsr         words
            lda         nwords
            beq         @line
            jsr         setting
            bra         @line

@big:
            lda         #E_TOOBIG
@error:
            jmp         mistake

@many:
            jmp         toomany

@ways:                                                      ; The root, and each directory on the way to a bind: there,
            LDR         r0, s_kroot                         ;   or an empty one bound there (the kernel's root's mnt)
            LDR         r1, s_kat
            lda         #MREPL
            jsr         BIND
            bcs         @error
            jsr         rootwp
            jsr         empty
            stz         slot
@bind:
            ldx         slot
            cpx         nt
            bcs         @done
            inc         slot
            lda         t_kind,X
            bpl         @bind
            lda         t_line,X
            sta         line
            jsr         path_a
            jsr         pubwp
            ldy         #PUBLEN
@part:
            iny
            lda         wp,Y
            beq         @bind
            cmp         #'/'
            bne         @part
            lda         #0
            sta         wp,Y
            phy
            jsr         empty
            ply
            lda         #'/'
            sta         wp,Y
            bra         @part

@done:
            stz         line
            lda         #$80
            sta         pub
            rts

; wp, a directory on the way to a bind: an empty one bound there, unless there's a directory
empty:
            jsr         stat_raw
            bcs         :+
            lda         sr + SR_QTYPE
            bpl         :+
            rts
:
            LDR         pa, wp + PUBLEN                     ; (A file bound there itself: a mistake)
            lda         #K_BIND
            jsr         intable
            lda         #E_NOTDIR
            bcc         wrong
            LDR         r0, s_empty
bind_wp:
            LDR         r1, wp
            lda         #MREPL
            jsr         BIND
            bcs         wrong
            rts
wrong:
            jmp         mistake

; A line's words done (nwords of them * 2, w)
setting:
            LDR         pb, s_bind
            ldx         #0
            jsr         wordis
            beq         @bind
            LDR         pb, s_allow
            jsr         wordis
            beq         @allow
            LDR         pb, s_listen
            jsr         wordis
            beq         @listen
            lda         #<s_unword
            ldx         #>s_unword
            jmp         mistake_s
@listen:
            lda         #<s_address
            ldx         #>s_address
            jmp         mistake_s

@bind:                                                      ; bind new old
            lda         nwords
            cmp         #3 * 2
            bne         @asbind
            ldx         #2 * 2
            lda         #K_BIND
            jsr         enter
            MOVR        r0, w + 2                           ; (New: there?  And a directory, for the root)
            LDR         r1, sr
            jsr         STAT
            bcs         mistake
            lda         (pa)
            bne         :+
            lda         sr + SR_QTYPE
            bmi         :+
            lda         #E_NOTDIR
            jmp         mistake
:
            MOVR        r0, w + 2
            jmp         bind_wp

@asbind:
            lda         #<s_asbind
            ldx         #>s_asbind
            jmp         mistake_s

@allow:                                                     ; allow who right path
            lda         nwords
            cmp         #4 * 2
            bne         @asallow
            LDR         pb, s_anyone
            ldx         #1 * 2
            jsr         wordis
            bne         @who
            ldx         #2 * 2
            LDR         pb, s_nothing
            jsr         wordis
            beq         @right                              ; (.A: 0, K_NOTHING)
            LDR         pb, s_read
            jsr         wordis
            beq         @read
            LDR         pb, s_write
            jsr         wordis
            bne         @asallow
            lda         #K_WRITE
            bra         @right
@read:
            lda         #K_READ
@right:
            ldx         #3 * 2
            jmp         enter

@asallow:
            lda         #<s_asallow
            ldx         #>s_asallow
            jmp         mistake_s
@who:
            lda         #<s_who
            ldx         #>s_who

; "exportfs: the settings file: line N: why", and the end: why the string at .X.A (mistake_s), or the error .A
mistake_s:
            sta         why
            stx         why + 1
            lda         #0
mistake:
            sta         err
            MOVR        sp, setf
            jmp         fatal

toomany:
            lda         #<s_lines
            ldx         #>s_lines
            jmp         mistake_s

; Word .X (its number * 2) the string at pb?  OUT: Z = 1 (.A = 0) it is.  Keeps .X
wordis:
            lda         w,X
            sta         pa
            lda         w + 1,X
            sta         pa + 1

; The strings at pa and pb the same?  OUT: Z = 1 (.A = 0) they are.  Keeps .X
same:
            jsr         within
            bcs         :+
            ora         #0
            rts
:
            lda         #1
            rts

; A line of the table: kind .A (K_*), its path word .X (its number * 2), made clean in its place: no / at its end (the
; root: nothing) or after another.  OUT: wp the path in the tree, pa the word.  Or a mistake: not from the root, a name
; that starts with a dot or is too long, there already, or no room
enter:
            pha
            lda         w,X
            sta         pa
            sta         nptr
            sta         tp
            lda         w + 1,X
            sta         pa + 1
            sta         nptr + 1
            sta         tp + 1
            lda         (pa)
            cmp         #'/'
            bne         @root
@elem:
            lda         (nptr)
            beq         @end
            cmp         #'/'
            bne         @name
            jsr         @on
            bra         @elem

@name:
            cmp         #'.'
            beq         @dot
            lda         #'/'
            jsr         put
            ldx         #SR_NAMELEN
@char:
            lda         (nptr)
            beq         @end
            cmp         #'/'
            beq         @elem
            jsr         put
            jsr         @on
            dex
            bne         @char
@long:
            lda         #E_NAMETOOLONG
            jmp         mistake
@full:
            jmp         toomany

@root:
            lda         #<s_root
            ldx         #>s_root
            jmp         mistake_s
@dot:
            lda         #<s_dot
            ldx         #>s_dot
            jmp         mistake_s
@twice:
            lda         #<s_twice
            ldx         #>s_twice
            jmp         mistake_s

@on:
            inc         nptr
            bne         :+
            inc         nptr + 1
:
            rts

@end:
            lda         #0
            sta         (tp)
            pla
            sta         kind
            jsr         intable
            bcc         @twice
            ldx         nt
            cpx         #NT
            bcs         @full
            lda         pa
            sta         t_lo,X
            lda         pa + 1
            sta         t_hi,X
            lda         kind
            sta         t_kind,X
            lda         line
            sta         t_line,X
            inc         nt
            jsr         pubwp
            bcs         @long
            rts

; Has the table the path at pa, as kind .A (a bind; or any allow)?  OUT: C = 0 it has
intable:
            sta         kind
            ldx         nt
@entry:
            dex
            bmi         @none
            lda         t_kind,X
            eor         kind
            bmi         @entry
            jsr         path_b
            jsr         same
            bne         @entry
            clc
            rts
@none:
            sec
            rts

; wp = the root and the path at pa.  OUT: C = 1, too long
pubwp:
            jsr         rootwp
            ldy         #0
:
            lda         (pa),Y
            sta         wp,X
            beq         :+
            iny
            inx
            cpx         #PATH_MAX + 1
            bne         :-
            rts                                             ; (C = 1)
:
            stx         wplen
            clc
            rts

; The next line's words: nwords (how many * 2), and where each is, ending in a 0, in its place in the text (w).  What's
; in quotes is as it is, and '' in them one quote; a # that starts a word, a comment
words:
            stz         nwords
@blank:
            jsr         getc
            cmp         #' '
            beq         @blank
            cmp         #LF
            beq         @done
            cmp         #'#'
            beq         @comment
            ldx         nwords
            cpx         #WMAX * 2
            bcs         @many
            tay
            sec
            lda         np
            sbc         #1
            sta         tp
            sta         w,X
            lda         np + 1
            sbc         #0
            sta         tp + 1
            sta         w + 1,X
            inx
            inx
            stx         nwords
            tya
@char:
            cmp         #QUOTE
            beq         @quote
            cmp         #' '
            beq         @end
            cmp         #LF
            beq         @end
            jsr         put
            jsr         getc
            bra         @char

@quote:
            jsr         getc
            cmp         #LF
            beq         @open
            cmp         #QUOTE
            bne         :+
            jsr         getc
            cmp         #QUOTE
            bne         @char
:
            jsr         put
            bra         @quote

@end:
            tax
            lda         #0
            sta         (tp)
            cpx         #LF
            bne         @blank
@done:
            rts

@comment:
            jsr         getc
            cmp         #LF
            bne         @comment
            rts

@many:
            lda         #<s_words
            ldx         #>s_words
            bra         :+
@open:
            lda         #<s_quote
            ldx         #>s_quote
:
            jmp         mistake_s

; .A = the text's next character: a tab or a CR a space, its end an LF (np left there); any other control character is a
; mistake.  Keeps .X, .Y
getc:
            lda         np
            cmp         at
            bne         :+
            lda         np + 1
            cmp         at + 1
            beq         @end
:
            lda         (np)
            inc         np
            bne         :+
            inc         np + 1
:
            cmp         #' '
            bcs         @done
            cmp         #TAB
            beq         @space
            cmp         #CR
            beq         @space
            cmp         #LF
            beq         @done
            lda         #<s_char
            ldx         #>s_char
            jmp         mistake_s
@space:
            lda         #' '
@done:
            rts
@end:
            lda         #LF
            rts

; .A at tp, and tp on.  Keeps .X, .Y
put:
            sta         (tp)
            inc         tp
            bne         :+
            inc         tp + 1
:
            rts

; Mount points dropped from this task's namespace: .A = 1, all but the tree's (PUB, and what's under it), so there's no
; other name to reach a file by; or 0, the tree's
nsdrop:
            sta         kind
            stz         nq
@entry:
            LDR         r0, inb
            ldx         nq
            lda         #$FF
            jsr         NSINFO
            bcs         @done                               ; (No more)
            LDR         pa, root
            LDR         pb, inb + NI_FROM
            jsr         within
            lda         #0
            rol
            eor         kind
            lsr                                             ; (C = 1: kept)
            bcc         :+
            inc         nq
            bra         @entry
:
            stz         r0
            stz         r0 + 1
            LDR         r1, inb + NI_FROM
            jsr         UNMOUNT
            bcc         @entry
            jmp         mistake
@done:
            rts

; ****************************************************************************
; Who may do what (-n).  The one who asks is anyone, whatever name an attach gives.  Without -n the table's empty, and
; anyone may do anything (canwrite, seen)

; What may be done with wp: .A = K_NOTHING, K_READ or K_WRITE, the longest path of an allow that it's at or under (none:
; K_READ).  If another has it with letters of the other case, the less of the two: a folder of a PC's takes either
right:
            lda         #ANYCASE
            sta         cmask
            jsr         @longest
            pha
            lda         #$FF
            sta         cmask
            jsr         @longest
            pla
            cmp         best
            bcc         :+
            lda         best
:
            ora         #0
            rts

@longest:
            lda         #K_READ
            sta         best
            stz         bestlen
            ldx         nt
@entry:
            dex
            bmi         @done
            lda         t_kind,X
            bmi         @entry
            jsr         path_a
            LDR         pb, wp + PUBLEN
            jsr         within
            bcs         @entry
            iny
            cpy         bestlen
            bcc         @entry
            sty         bestlen
            lda         t_kind,X
            sta         best
            bra         @entry
@done:
            lda         best
            rts

; May wp be written?  OUT: C = 0 it may
canwrite:
            bit         pub
            bpl         :+
            jsr         right
            cmp         #K_WRITE
            bcc         @no
:
            clc
            rts
@no:
            sec
            rts

; wp may be written, or an Rerror, not back here
mustwrite:
            jsr         canwrite
            bcs         :+
            rts
:
            jmp         denied

; May wp be made, removed or renamed (its name be another's)?  Or an Rerror, not back here: the root; (-n) a bind's place
; or a directory on the way to one; if it, or the directory it's in, can't be written.  wp as it was
mustchange:
            jsr         isroot
            beq         @no
            bit         pub
            bpl         @done
            lda         #ANYCASE                            ; (A PC's folder has its names in either case)
            sta         cmask
            ldx         nt
            jsr         onbind
            ldy         #$FF
            sty         cmask
            bcc         @no
            jsr         mustwrite
            lda         wplen
            pha
            jsr         up
            jsr         mustwrite
            ldx         wplen
            lda         #'/'
            sta         wp,X
            pla
            sta         wplen
@done:
            rts
@no:
            bit         pub
            bmi         :+
            jmp         rerr_inval
:
            jmp         denied

; May wp be seen?  OUT: C = 0 it may; way <> 0: only as a directory on the way to something that may
seen:
            stz         way
            bit         pub
            bpl         :+
            jsr         right
            bne         :+
            inc         way
            lda         #K_READ
            jmp         onway
:
            clc
            rts

; Is wp a directory on the way to the path of an allow of .A or more?  OUT: C = 0 it is
onway:
            sta         kind
            ldx         nt
@entry:
            dex
            bmi         @none
            lda         t_kind,X
            bmi         @entry
            cmp         kind
            bcc         @entry
            jsr         wpwithin
            bcs         @entry
            beq         @entry
            rts
@none:
            sec
            rts

; Is wp a bind's place, or on the way to it, of the .X first in the table?  OUT: C = 0 it is, .X = which (the last), Z = 1
; its place itself, .Y = wp's length in the tree
onbind:
            dex
            bmi         :+
            lda         t_kind,X
            bpl         onbind
            jsr         wpwithin
            bcs         onbind
            rts
:
            sec
            rts

; Is table line .X's path at wp, or under it?  OUT: as within's
wpwithin:
            jsr         path_b
            LDR         pa, wp + PUBLEN

; Is the path at pb the one at pa, or under it (whole names)?  Bits not in cmask don't count.  OUT: C = 0 it is: .A = 0
; (Z = 1) the same, or a /; .Y = pa's length.  Keeps .X
within:
            ldy         #0
:
            lda         (pa),Y
            beq         :+
            eor         (pb),Y
            and         cmask
            bne         @no
            iny
            bra         :-
:
            lda         (pb),Y
            beq         @yes
            cmp         #'/'
            bne         @no
@yes:
            clc
            ora         #0
            rts
@no:
            sec
            rts

; pa, or pb, = table line .X's path.  Keeps .X, .Y
path_a:
            lda         t_lo,X
            sta         pa
            lda         t_hi,X
            sta         pa + 1
            rts
path_b:
            lda         t_lo,X
            sta         pb
            lda         t_hi,X
            sta         pb + 1
            rts

; The directory (slot's fid) read: its next entry's record in sr, wp its path, sp its name.  OUT: C = 0; or C = 1, .A
; (Z) = 0 no more, or an error.  With -n, first what the binds put in it, then what's there but what they hide, and
; nothing that mayn't be seen
dirnext:
            LDR         sp, sr + SR_NAME
            bit         pub
            bpl         @read
            ldx         slot
            jsr         fpath
@bind:
            jsr         fp_wp
            ldx         slot
            lda         f_syn,X
            cmp         nt
            bcs         @read
            inc         f_syn,X
            tax
            lda         t_kind,X
            bpl         @bind
            jsr         wpwithin
            bcs         @bind
            beq         @bind
            phx
            tya                                             ; (The name after wp and its /)
            sec
            adc         pb
            sta         nptr
            lda         pb + 1
            adc         #0
            sta         nptr + 1
            jsr         @app
            plx
            jsr         onbind                              ; (Not one a line before it put there)
            bcc         @bind
            jsr         stat_wp
            bcc         @name
            cmp         #E_MFILE
            bne         @bind
@failed:
            sec
            rts

@read:
            LDR         r0, sr
            LDR         r1, SR_SIZE
            ldx         slot
            lda         f_fd,X
            jsr         READ
            bcs         @failed
            eor         #SR_SIZE
            beq         :+
            lda         #0
            sec
            rts
:
            bit         pub
            bpl         @done
            LDR         nptr, sr + SR_NAME
            jsr         @app
            bcs         @skip
            ldx         nt
            jsr         onbind
            bcc         @skip
            jsr         seen
            bcs         @skip
            jsr         waydir
            bcc         @name
@skip:
            jsr         fp_wp
            bra         @read

@name:
            jsr         lastname
@done:
            clc
            rts

@app:                                                       ; wp on by the name at nptr (to its 0, or a /)
            ldy         #$FF
:
            iny
            lda         (nptr),Y
            beq         :+
            cmp         #'/'
            bne         :-
:
            sty         len
            stz         len + 1
            jmp         app

; sr's qid, if wp is an empty directory bound on the way to something: one of its own, not the one they're all binds of
; (its path: the last such bind's number, and wp's length)
wayqid:
            bit         pub
            bpl         @done
            lda         sr + SR_DEV
            cmp         #'/'
            bne         @done
            ldx         nt
            jsr         onbind
            bcs         @done
            stx         tmp
:
            beq         @done                               ; (A bind's place: what's bound)
            jsr         onbind
            bcc         :-
            lda         tmp
            sta         sr + SR_QPATH
            lda         wplen
            sta         sr + SR_QPATH + 1
            stz         sr + SR_QPATH + 2
            lda         #$80
            sta         sr + SR_QPATH + 3
@done:
            rts

.rodata
s_chan:     .byte       "/dev/ser9p", 0
s_usage:    .byte       "usage: exportfs [-r root | -n settings] [file]", LF, 0
s_ustat:    .byte       "usage", 0
s_me:       .byte       "exportfs: ", 0
s_colon:    .byte       ": ", 0
s_nl:       .byte       LF, 0
s_9p2000:   .byte       "9P2000", 0
s_unknown:  .byte       "unknown", 0
s_hydra:    .byte       "hydra", 0
s_slash:    .byte       "/", 0
s_ser:      .byte       "ser", 0
s_kroot:    .byte       "#/", 0                             ; (The kernel's root, a moment ...
s_kat:      .byte       "/-", 0                             ;   here ...
s_empty:    .byte       "/-/mnt", 0                         ;   for the empty directory in it)
s_line:     .byte       "line ", 0
s_bind:     .byte       "bind", 0
s_allow:    .byte       "allow", 0
s_listen:   .byte       "listen", 0
s_anyone:   .byte       "anyone", 0
s_nothing:  .byte       "nothing", 0
s_read:     .byte       "read", 0
s_write:    .byte       "write", 0
s_unword:   .byte       "it starts with bind or allow", 0
s_asbind:   .byte       "it's bind new old", 0
s_asallow:  .byte       "it's allow anyone read, write or nothing, path", 0
s_who:      .byte       "it's anyone: there's no way yet to know who's asking", 0
s_address:  .byte       "listen: the address is the PC's --9p's", 0
s_root:     .byte       "a path here starts with a /", 0
s_dot:      .byte       "no names that start with a dot", 0
s_twice:    .byte       "that path has a line already", 0
s_lines:    .byte       "too many lines", 0
s_words:    .byte       "too many words", 0
s_quote:    .byte       "a quote isn't closed", 0
s_char:     .byte       "a control character", 0
s_denied:   .byte       "Permission denied", 0
s_noauth:   .byte       "authentication not required", 0
s_small:    .byte       "version: message size too small", 0
s_nofid:    .byte       "unknown fid", 0
s_inuse:    .byte       "fid already in use", 0
s_isopen:   .byte       "fid already open", 0
s_notopen:  .byte       "fid not open", 0
s_many:     .byte       "too many names in a walk", 0
; The errors as Unix's strings (strerror's: Linux's 9P client turns them into its errno)
e_codes:    .byte       E_NOENT, E_EXIST, E_NOTDIR, E_ISDIR, E_NOTEMPTY, E_PERM, E_ROFS, E_IO, E_INVAL, E_NOSPC
            .byte       E_BADF, E_MFILE, E_NFILE, E_BUSY, E_NAMETOOLONG, E_NOSYS, E_NODEV, E_PIPE, E_INTR, E_NOMEM
            .byte       E_AGAIN, E_TOOBIG, 0
e_strs:     .word       e_noent, e_exist, e_notdir, e_isdir, e_notempty, e_perm, e_rofs, e_io, e_inval, e_nospc
            .word       e_badf, e_mfile, e_nfile, e_busy, e_nametoolong, e_nosys, e_nodev, e_pipe, e_intr, e_nomem
            .word       e_again, e_toobig
e_noent:    .byte       "No such file or directory", 0
e_exist:    .byte       "File exists", 0
e_notdir:   .byte       "Not a directory", 0
e_isdir:    .byte       "Is a directory", 0
e_notempty: .byte       "Directory not empty", 0
e_perm:     .byte       "Operation not permitted", 0
e_rofs:     .byte       "Read-only file system", 0
e_io:       .byte       "Input/output error", 0
e_inval:    .byte       "Invalid argument", 0
e_nospc:    .byte       "No space left on device", 0
e_badf:     .byte       "Bad file descriptor", 0
e_mfile:    .byte       "Too many open files", 0
e_nfile:    .byte       "Too many open files in system", 0
e_busy:     .byte       "Device or resource busy", 0
e_nametoolong: .byte    "File name too long", 0
e_nosys:    .byte       "Function not implemented", 0
e_nodev:    .byte       "No such device", 0
e_pipe:     .byte       "Broken pipe", 0
e_intr:     .byte       "Interrupted system call", 0
e_nomem:    .byte       "Cannot allocate memory", 0
e_again:    .byte       "Resource temporarily unavailable", 0
e_toobig:   .byte       "File too large", 0
.assert     e_strs - e_codes = (e_noent - e_strs) / 2 + 1, error, "e_codes and e_strs: one each"
