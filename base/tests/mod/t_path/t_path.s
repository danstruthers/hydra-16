; ****************************************************************************
; t_path - paths of PATH_MAX (127) characters, run as init with t_srv (#T), t_child and t_long (#L: every name is
; there, and it keeps the last one it got): OPEN, STAT, CREATE, REMOVE and CHDIR of one that long, and of one a
; character longer (E_NAMETOOLONG); FD2PATH, TASKREAD's TR_FD and /proc/N/fd with it; a relative name after a long
; current directory; a child's current directory, its parent's as it was started; a mount point of MOUNT_MAX (63)
; characters, with names of 127 under it, and one of 64 refused; a bound path the same, and what was there left as
; it was; and the time an OPEN and a SPAWN take.

.include "hydra.inc"
.include "hyx2.inc"
.include "macros.inc"
.include "testlib.inc"

            HYX2_PROGRAM "t_path", main

LONGEST         = 127                                       ; (Numbers, not PATH_MAX and MOUNT_MAX: what they're
MOUNTS          = 63                                        ;   to be is what's tested)
.assert     PATH_MAX = LONGEST, warning, "t_path: PATH_MAX isn't 127"

.zeropage
fd:         .res        1
child:      .res        1
len:        .res        1
last:       .res        1
n:          .res        1
total:      .res        2
ptr:        .res        2

.bss
name:       .res        192                                 ; The name asked for
got:        .res        256                                 ; What came back
buf:        .res        256
stat:       .res        SR_SIZE
text:       .res        1024

.code

; name = the string at prefix, then x's, its whole length length, its last character final
.macro NAME_  prefix, length, final
            LDR         r0, prefix
            ldx         #final
            lda         #length
            jsr         mkname
.endmacro

; name = itself, a / after it, then x's to length, its last character final
.macro UNDER_ length, final
            jsr         slash
            NAME_       name, length, final
.endmacro

; Call routine with r0 = the string at label (.A, .X as they are)
.macro R0_    label
            LDR         r0, label
.endmacro

; .A = 0 if #L was last asked for name, from its character ofs on
.macro SERVED_ ofs
            LDR         ptr, name + ofs
            jsr         served
.endmacro

; .A = 0 if got is the string at label
.macro GOT_   label
            LDR         ptr, label
            jsr         same
.endmacro

; Bind new at old with flags.  OUT: C, .A
.macro BIND_  new, old, flags
            LDR         r0, new
            LDR         r1, old
            lda         #flags
            jsr         BIND
.endmacro

main:
            stz         T_FAILS
            LDR         r0, s_out                           ; Fds 0-2: #T/out
            lda         #O_RDWR
            jsr         OPEN
            lda         #0
            jsr         DUP
            lda         #0
            jsr         DUP

; ---- A name of 127 characters, and what gives it back
            NAME_       s_l, LONGEST, 'f'
            jsr         open
            EXPECT_OK   "OPEN of a name of 127 characters"
            SERVED_     3
            EXPECT_A    0, "its server gets it whole"
            R0_         got
            lda         fd
            jsr         FD2PATH
            GOT_        name
            EXPECT_A    0, "FD2PATH: whole"
            lda         fd
            sta         r2
            stz         r2 + 1
            R0_         buf
            lda         #$FF
            ldx         #TR_FD
            jsr         TASKREAD
            lda         buf + FI_DEV
            EXPECT_A    'L', "TASKREAD's TR_FD: its device"
            LDR         ptr, buf + FI_NAME
            jsr         copygot
            GOT_        name
            EXPECT_A    0, "TASKREAD's TR_FD: its name, whole"
            jsr         procfd
            EXPECT_A    0, "/proc/N/fd: its name, whole, and a new line"
            lda         fd
            jsr         CLOSE
            R0_         name
            LDR         r1, stat
            jsr         STAT
            EXPECT_OK   "STAT of 127"
            NAME_       s_l, LONGEST, 'c'
            R0_         name
            lda         #O_RDWR
            ldx         #0
            jsr         CREATE
            php
            pha
            sta         fd
            jsr         CLOSE
            pla
            plp
            EXPECT_OK   "CREATE of 127"
            SERVED_     3
            EXPECT_A    0, "its server gets it whole"
            NAME_       s_l, LONGEST, 'r'
            R0_         name
            jsr         REMOVE
            EXPECT_OK   "REMOVE of 127"
            SERVED_     3
            EXPECT_A    0, "its server gets it whole"

; ---- 128: refused
            NAME_       s_l, LONGEST + 1, 'd'
            jsr         open
            EXPECT_ERR  E_NAMETOOLONG, "OPEN of 128: E_NAMETOOLONG"
            R0_         name
            LDR         r1, stat
            jsr         STAT
            EXPECT_ERR  E_NAMETOOLONG, "STAT of 128"
            R0_         name
            lda         #O_RDWR
            ldx         #0
            jsr         CREATE
            EXPECT_ERR  E_NAMETOOLONG, "CREATE of 128"
            R0_         name
            jsr         REMOVE
            EXPECT_ERR  E_NAMETOOLONG, "REMOVE of 128"
            R0_         name
            jsr         CHDIR
            EXPECT_ERR  E_NAMETOOLONG, "CHDIR to 128"
            R0_         name
            stz         r1
            stz         r1 + 1
            lda         #0
            jsr         SPAWN
            EXPECT_ERR  E_NAMETOOLONG, "SPAWN of 128"

; ---- The current directory
            BIND_       s_l, s_root, MREPL
            NAME_       s_root, LONGEST, 'd'
            R0_         name
            jsr         CHDIR
            EXPECT_OK   "CHDIR to a directory of 127 characters"
            jsr         getcwd
            EXPECT_A    LONGEST, "GETCWD: 127"
            GOT_        name
            EXPECT_A    0, "and whole"
            NAME_       s_none, 1, 'f'
            jsr         open
            EXPECT_ERR  E_NAMETOOLONG, "a relative name there: too long with it"
            NAME_       s_root, 100, 'd'
            R0_         name
            jsr         CHDIR
            EXPECT_OK   "CHDIR to 100"
            NAME_       s_none, LONGEST - 101, 'f'
            jsr         open
            EXPECT_OK   "OPEN of a relative name of 26 there: 127 in all"
            lda         fd
            jsr         CLOSE
            jsr         getserved                           ; (/ and 99, a /, 26: less the first /)
            EXPECT_A    LONGEST - 1, "its server gets the 126 after the /"
            LDR         ptr, got + 100
            jsr         copygot
            GOT_        name
            EXPECT_A    0, "the relative name last"
            NAME_       s_none, LONGEST - 100, 'f'
            jsr         open
            EXPECT_ERR  E_NAMETOOLONG, "OPEN of 27 there: E_NAMETOOLONG"

; ---- A child's: its parent's as it was started
            NAME_       s_root, 100, 'd'
            lda         #0
            jsr         start
            EXPECT_OK   "SPAWN of a child, from there"
            jsr         childcwd
            GOT_        name
            EXPECT_A    0, "its current directory is its parent's, whole"
            R0_         s_root
            jsr         CHDIR
            jsr         childcwd
            GOT_        name
            EXPECT_A    0, "and its own: its parent's changed since"
            jsr         stop
            lda         #0
            jsr         start
            jsr         childcwd
            GOT_        s_root
            EXPECT_A    0, "the next child's, its parent at /: /"
            jsr         stop
            NAME_       s_root, 90, 'd'
            R0_         name
            jsr         CHDIR
            lda         #SPAWN_NEWNS
            jsr         start
            jsr         childcwd
            GOT_        name
            EXPECT_A    0, "with SPAWN_NEWNS too"
            jsr         stop
            R0_         s_root
            jsr         CHDIR

; ---- Mount points: 63 characters, and names of 127 under one
            NAME_       s_root, MOUNTS, 'm'
            BIND_       s_l, name, MREPL
            EXPECT_OK   "BIND at a mount point of 63 characters"
            jsr         nsfind
            EXPECT_A    0, "NSINFO: the mount point, whole"
            UNDER_      LONGEST, 'f'
            jsr         open
            EXPECT_OK   "OPEN of 127 under it"
            lda         fd
            jsr         CLOSE
            SERVED_     MOUNTS + 1
            EXPECT_A    0, "its server gets what's after the mount point"
            NAME_       s_root, MOUNTS, 'm'
            stz         r0
            stz         r0 + 1
            LDR         r1, name
            jsr         UNMOUNT
            EXPECT_OK   "UNMOUNT of it"
            jsr         nsfind
            EXPECT_A    1, "NSINFO: gone"
            NAME_       s_root, MOUNTS + 1, 'm'
            BIND_       s_l, name, MREPL
            EXPECT_ERR  E_NAMETOOLONG, "BIND at one of 64: E_NAMETOOLONG"
            BIND_       s_l, name, MAFTER
            EXPECT_ERR  E_NAMETOOLONG, "BIND after what's at one of 64: E_NAMETOOLONG"
            stz         r0
            stz         r0 + 1
            LDR         r1, name
            ldx         #'L'
            lda         #MREPL
            jsr         MOUNT
            EXPECT_ERR  E_NAMETOOLONG, "MOUNT at one of 64: E_NAMETOOLONG"
            stz         r0
            stz         r0 + 1
            LDR         r1, name
            jsr         UNMOUNT
            EXPECT_ERR  E_NAMETOOLONG, "UNMOUNT of one of 64: E_NAMETOOLONG"
            jsr         entries
            EXPECT_A    1, "NSINFO: / alone, as it was"

; ---- Bound paths: 63 characters
            NAME_       s_l, 3 + MOUNTS, 'd'
            BIND_       name, s_m, MREPL
            EXPECT_OK   "BIND of a path of 63 characters (in its device) at /m"
            NAME_       s_mx, 3 + LONGEST - MOUNTS - 1, 'f'
            jsr         open
            EXPECT_OK   "OPEN under it: 127 in its device"
            lda         fd
            jsr         CLOSE
            jsr         getserved
            EXPECT_A    LONGEST, "its server gets the 127"
            NAME_       s_mx, 3 + LONGEST - MOUNTS, 'f'
            jsr         open
            EXPECT_ERR  E_NAMETOOLONG, "OPEN of one more: E_NAMETOOLONG"
            NAME_       s_l, 3 + MOUNTS + 1, 'd'
            BIND_       name, s_m, MREPL
            EXPECT_ERR  E_NAMETOOLONG, "BIND of a path of 64 at /m: E_NAMETOOLONG"
            BIND_       name, s_m, MBEFORE
            EXPECT_ERR  E_NAMETOOLONG, "before what's there: E_NAMETOOLONG"
            jsr         entries
            EXPECT_A    2, "NSINFO: / and /m, no more"
            NAME_       s_mx, 4, 'f'
            jsr         open
            lda         fd
            jsr         CLOSE
            jsr         getserved
            EXPECT_A    MOUNTS + 2, "what was at /m is there still"

; ---- The time an OPEN and a CLOSE take, 32 times: a name of 12, of 60; a relative one of 5 in a directory of 7; a
; # name of 9.  And a SPAWN and a WAIT of a program that ends at once, 8 times
            R0_         s_t7
            jsr         CHDIR
            LDR         ptr, s_t12
            MARK        "<open12"
            jsr         opens
            MARK        "open12>"
            NAME_       s_root, 60, 'f'
            LDR         ptr, name
            MARK        "<open60"
            jsr         opens
            MARK        "open60>"
            LDR         ptr, s_t5
            MARK        "<openrel"
            jsr         opens
            MARK        "openrel>"
            LDR         ptr, s_t9
            MARK        "<opendev"
            jsr         opens
            MARK        "opendev>"
            lda         #8
            sta         n
            MARK        "<spawn"
@spawn:
            R0_         s_child
            LDR         r1, s_e
            lda         #0
            jsr         SPAWN
            stz         r0
            stz         r0 + 1
            jsr         WAIT
            dec         n
            bne         @spawn
            MARK        "spawn>"
            NAME_       s_root, 100, 'd'                    ; (And from a long directory)
            R0_         name
            jsr         CHDIR
            lda         #8
            sta         n
            MARK        "<spawnlong"
@spawn_long:
            R0_         s_child
            LDR         r1, s_e
            lda         #0
            jsr         SPAWN
            stz         r0
            stz         r0 + 1
            jsr         WAIT
            dec         n
            bne         @spawn_long
            MARK        "spawnlong>"
            SAY         ""
            DONE        "t_path"

; The string at ptr opened and closed, 32 times
opens:
            lda         #32
            sta         n
:
            MOVR        r0, ptr
            lda         #O_READ
            jsr         OPEN
            jsr         CLOSE
            dec         n
            bne         :-
            rts

; name = the string at r0, then x's, its whole length .A (at least the string's), its last character .X
mkname:
            sta         len
            stx         last
            ldy         #0
:
            lda         (r0),Y
            beq         :+
            sta         name,Y
            iny
            bne         :-
:
            cpy         len
            bcs         :+
            lda         #'x'
            sta         name,Y
            iny
            bra         :-
:
            lda         last
            sta         name - 1,Y
            lda         #0
            sta         name,Y
            rts

; A / after name
slash:
            ldx         #0
:
            lda         name,X
            beq         :+
            inx
            bra         :-
:
            lda         #'/'
            sta         name,X
            stz         name + 1,X
            rts

; name opened for reading: fd.  OUT: as OPEN's
open:
            LDR         r0, name
            lda         #O_READ
            jsr         OPEN
            sta         fd
            rts

; got = the last name #L was asked for.  OUT: .A = its length
getserved:
            LDR         r0, s_last
            lda         #O_READ
            jsr         OPEN
            sta         child
            LDR         r0, got
            LDR         r1, 255
            lda         child
            jsr         READ
            tax
            stz         got,X
            phx
            lda         child
            jsr         CLOSE
            pla
            rts

; .A = 0 if that's the string at ptr
served:
            jsr         getserved
; .A = 0 if got is the string at ptr, else 1
same:
            ldy         #0
:
            lda         (ptr),Y
            cmp         got,Y
            bne         @no
            cmp         #0
            beq         @yes
            iny
            bne         :-
@no:
            lda         #1
@yes:
            rts

; got = the string at ptr
copygot:
            ldy         #0
:
            lda         (ptr),Y
            sta         got,Y
            beq         :+
            iny
            bne         :-
:
            rts

; got = this task's current directory.  OUT: .A = its length
getcwd:
            LDR         r0, got
            jmp         GETCWD

; A child that waits, started with the flags .A
start:
            pha
            LDR         r0, s_child
            LDR         r1, s_p
            pla
            jsr         SPAWN
            sta         child
            rts

; got = its current directory
childcwd:
            LDR         r0, got
            lda         child
            ldx         #TR_CWD
            jmp         TASKREAD

; It ends
stop:
            lda         child
            jsr         WAKE
            stz         r0
            stz         r0 + 1
            lda         child
            jmp         WAIT

; .A = the entries in this task's namespace (NSINFO)
entries:
            stz         n
:
            LDR         r0, buf
            ldx         n
            lda         #$FF
            jsr         NSINFO
            bcs         :+
            inc         n
            bra         :-
:
            lda         n
            rts

; .A = 0 if one of them is at name (whole), else 1
nsfind:
            stz         n
:
            LDR         r0, buf
            ldx         n
            lda         #$FF
            jsr         NSINFO
            lda         #1
            bcs         :+
            LDR         ptr, buf + NI_FROM
            jsr         copygot
            LDR         ptr, name
            jsr         same
            beq         :+
            inc         n
            bra         :-
:
            rts

; .A = 0 if this task's /proc file fd (it's task 1) has name, then a new line
procfd:
            LDR         r0, s_procfd
            lda         #O_READ
            jsr         OPEN
            sta         child
            LDR         total, text
@read:
            MOVR        r0, total
            LDR         r1, 255
            lda         child
            jsr         READ
            bcs         @end
            cmp         #0
            beq         @end
            clc
            adc         total
            sta         total
            bcc         @read
            inc         total + 1
            bra         @read

@end:
            lda         #0
            sta         (total)
            lda         child
            jsr         CLOSE
            LDR         ptr, text                           ; Every place in it
@place:
            lda         (ptr)
            beq         @no
            ldy         #0
:
            lda         name,Y
            beq         @whole
            cmp         (ptr),Y
            bne         @next
            iny
            bne         :-
@next:
            inc         ptr
            bne         @place
            inc         ptr + 1
            bra         @place

@whole:
            lda         (ptr),Y
            cmp         #LF
            bne         @next
            lda         #0
            rts

@no:
            lda         #1
            rts

.rodata
s_out:      .byte       "#T/out", 0
s_l:        .byte       "#L/", 0
s_last:     .byte       "#L/last", 0
s_root:     .byte       "/", 0
s_none:     .byte       0
s_m:        .byte       "/m", 0
s_mx:       .byte       "/m/", 0
s_t12:      .byte       "/lib/startup", 0
s_t7:       .byte       "/abc/ad", 0
s_t5:       .byte       "file5", 0
s_t9:       .byte       "#L/file9x", 0
s_procfd:   .byte       "#p/1/fd", 0
s_child:    .byte       "#m/t_child", 0
s_p:        .byte       "p", 0, 0
s_e:        .byte       "eA", 0, 0
