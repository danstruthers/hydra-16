; ****************************************************************************
; hybase [-m] [file [name]] - HyBase (#h, the databases' driver) running, and at /db: started if it wasn't, and mounted in the
; namespace of the task this runs in (a shell's, that runs it so: ../../lib/nsctl.s's kind).  With a file, its database is open too,
; as name (its file's, up to the first .), and /db/name said; -m makes it first.  One that's open already as that is left so.  With none,
; the databases open are said.  The driver has a namespace of its own, so a file's whole name is given to it, and one in /ram by its device's.

.include "hydra.inc"
.include "hyx2.inc"
.include "macros.inc"
.include "toollib.inc"

            HYX2_PROGRAM "hybase", main

F_M             = $01                                       ; -m
LIST_MAX        = 768                                       ; /db/ctl: four lines at most, of a name and a path

.zeropage
file:       .res        2                                   ; The file, as it was given
p:          .res        2
d:          .res        2                                   ; Where add adds

.bss
fd:         .res        1
path:       .res        PATH_MAX * 2 + 2                    ; Its whole name
line:       .res        5 + PATH_MAX * 3 + 5                ; "open NAME FILE", and the line's end
name:       .res        PATH_MAX + 1
list:       .res        LIST_MAX + 1
ram:        .res        PATH_MAX * 2 + 2                    ; (Path, before its /ram/ is made #fr/N/)
task:       .res        5                                   ; $task

.code
main:
            jsr         tl_start
            jsr         tl_count
            cmp         #3
            bcc         :+
@usage:
            jmp         tl_badusage
:
            lda         tl_flags                            ; (-m: of a file)
            beq         :+
            jsr         tl_count
            cmp         #0
            beq         @usage
:
            jsr         running
            bcc         :+
            LDR         r0, tl_name                         ; "hybase: hybase: no free task"
@failed:
            jsr         tl_err
            jmp         tl_end
:
            jsr         read_list
            lda         (tl_arg)
            bne         :+
            LDR         r0, list
            jsr         tl_puts
            jmp         tl_end
:
            MOVR        file, tl_arg
            jsr         tl_next
            beq         :+
            MOVR        r0, tl_arg
            jsr         take_name
            bra         @named
:
            MOVR        r0, file
            jsr         tl_base
            jsr         take_name
            ldx         #0                                  ; Up to its first .
:
            lda         name,X
            beq         @named
            inx
            cmp         #'.'
            bne         :-
            stz         name - 1,X
@named:
            jsr         whole
            bcs         @bad
            LDR         d, line                             ; "open NAME FILE"
            LDR         r0, s_open
            jsr         add
            LDR         r0, name
            jsr         add
            lda         #' '
            jsr         add_byte
            LDR         r0, path
            jsr         add
            lda         #LF
            jsr         add_byte
            jsr         is_open
            beq         @there
            lda         tl_flags
            beq         :+
            ldx         #3                                  ; (Or make)
@make:
            lda         s_make,X
            sta         line,X
            dex
            bpl         @make
:
            jsr         send
            bcs         @bad
@there:
            LDR         r0, s_name
            jsr         tl_puts
            LDR         r0, name
            jsr         tl_puts
            jsr         tl_nl
            jmp         tl_end

@bad:
            pha
            MOVR        r0, file
            pla
            jmp         @failed

; The driver's at /db, started if need be.  OUT: C = 0; or C = 1, .A = the error
running:
            jsr         @mount
            bcc         @done
            cmp         #E_NODEV
            sec
            bne         @done
            LDR         r0, tl_name
            stz         r1
            stz         r1 + 1
            jsr         DRIVER_START
            bcs         @done
@mount:
            stz         r0
            stz         r0 + 1
            LDR         r1, s_db
            ldx         #'h'
            lda         #0
            jsr         MOUNT
@done:
            rts

; List = /db/ctl's text, zero-terminated ("" if it can't be read)
read_list:
            stz         list
            LDR         r0, s_ctl
            lda         #O_READ
            jsr         OPEN
            bcs         @done
            sta         fd
            LDR         r0, list
            LDR         r1, LIST_MAX
            lda         fd
            jsr         READ
            bcs         @close
            clc
            adc         #<list
            sta         p
            txa
            adc         #>list
            sta         p + 1
            lda         #0
            sta         (p)
@close:
            lda         fd
            jmp         CLOSE
@done:
            rts

; Name = the string at r0
take_name:
            ldy         #0
:
            lda         (r0),Y
            sta         name,Y
            beq         :+
            iny
            cpy         #PATH_MAX
            bcc         :-
            lda         #0
            sta         name,Y
:
            rts

; The string at r0, or byte .A, added at d, and a 0 after it.  Modifies .A, r0
add:
            lda         (r0)
            beq         add_end
            jsr         add_byte
            inc         r0
            bne         add
            inc         r0 + 1
            bra         add

add_byte:
            sta         (d)
            inc         d
            bne         add_end
            inc         d + 1
add_end:
            lda         #0
            sta         (d)
            rts

; Path = the file's whole name.  OUT: C = 0; or C = 1, .A = the error ($task: there's none)
whole:
            LDR         d, path
            lda         (file)
            cmp         #'#'
            beq         @given
            cmp         #'/'
            beq         @given
            LDR         r0, path                            ; From the current directory
            jsr         GETCWD
            clc
            adc         d
            sta         d
            bcc         :+
            inc         d + 1
:
            lda         path + 1                            ; (/ alone ends with one)
            beq         @given
            lda         #'/'
            jsr         add_byte
@given:
            MOVR        r0, file
            jsr         add
            ldx         #4                                  ; In /ram, the shell's own: #fr/N, N its login shell's task
:
            lda         path,X
            cmp         s_ram,X
            bne         @ok
            dex
            bpl         :-
            LDR         r0, s_task
            LDR         r1, task
            LDR         r2, 4
            stz         r3
            stz         r3 + 1
            lda         #$FF
            jsr         ENV_GET
            bcs         @done
            tax
            stz         task,X
            ldx         #0                                  ; (What's past /ram/ kept)
:
            lda         path + 5,X
            sta         ram,X
            beq         :+
            inx
            bne         :-
:
            LDR         d, path
            LDR         r0, s_area
            jsr         add
            LDR         r0, task
            jsr         add
            lda         #'/'
            jsr         add_byte
            LDR         r0, ram
            jsr         add
@ok:
            clc
@done:
            rts

; Is line one of list's?  OUT: Z = 1 yes
is_open:
            LDR         p, list
@line:
            lda         (p)
            beq         @no
            ldy         #0
:
            lda         line,Y
            beq         @done                               ; (All of it, its line's end too)
            cmp         (p),Y
            bne         @next
            iny
            bne         :-
@next:
            lda         (p)                                 ; The next line
            beq         @no
            inc         p
            bne         :+
            inc         p + 1
:
            cmp         #LF
            bne         @next
            bra         @line

@no:
            lda         #1
@done:
            rts

; Line written to /db/ctl.  OUT: C = 0; or C = 1, .A = the error
send:
            sec                                             ; r1 = its length
            lda         d
            sbc         #<line
            sta         p
            lda         d + 1
            sbc         #>line
            sta         p + 1
            LDR         r0, s_ctl
            lda         #O_WRITE
            jsr         OPEN
            bcs         @done
            sta         fd
            LDR         r0, line
            MOVR        r1, p
            lda         fd
            jsr         WRITE
            php
            pha
            lda         fd
            jsr         CLOSE
            pla
            plp
@done:
            rts

.rodata
s_db:       .byte       "/db", 0
s_ctl:      .byte       "/db/ctl", 0
s_name:     .byte       "/db/", 0
s_ram:      .byte       "/ram/"
s_area:     .byte       "#fr/", 0
s_task:     .byte       "task", 0
s_open:     .byte       "open ", 0
s_make:     .byte       "make"
tl_name:    .byte       "hybase", 0
tl_flagset: .byte       "m", 0
tl_usage:   .byte       "hybase [-m] [file [name]]", 0

.include "toollib.s"
