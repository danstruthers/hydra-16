; ****************************************************************************
; xargs [-n N] command [argument ...] - the lines of fd 0, each an argument, given to command after its own arguments:
; as many at a time as there's room for (ARGS_ROOM bytes, its own arguments with them), and command run again for the next, till
; there are no more (none at all: it isn't run).  ls | grep '\.txt$' | xargs rm removes any number of files.  -n: N of
; them at a time at most.  An argument that's {} is where they go, if that isn't the end: ... | xargs cp '{}' /sd/1.
;   A line is one argument, its spaces and all (254 characters at most); an empty one is none.  command is a program, found as rc finds one
; ($path), with its input empty (/dev/null: fd 0 is the lines'); it runs in this task if it's a bank program.  One that
; ends with a status doesn't stop the rest: xargs ends with the last such status, or 1 if an argument was too long.

.include "hydra.inc"
.include "hyx2.inc"
.include "macros.inc"
.include "toollib.inc"

            HYX2_PROGRAM "xargs", main

F_N             = $01           ; -n
ARGS_ROOM       = 1024          ; A command's arguments, in bytes: each one's 0, and the empty one that ends them
LINE_MAX        = 254           ; A line's characters, at most

; What the kernel's given, in memory past the break (a program run in this task can't take its own bank's): ...
BK_MAP          = 0                                         ; The fd map: a count, and three fds ...
BK_MSG          = 4                                         ;   the program's exit message ...
BK_PATH         = 36                                        ;   its path ...
BK_SIZE         = BK_PATH + PATH_MAX + 1                    ;   and (at args) its arguments

.zeropage
cmd:        .res        2                                   ; The command's name
after:      .res        2                                   ; Its arguments past the {} (none: an empty list)
block:      .res        2                                   ; The memory past the break ...
path:       .res        2                                   ;   its path in it ...
args:       .res        2                                   ;   and its arguments: ARGS_ROOM bytes ...
pos:        .res        2                                   ;     where the next goes in them ...
own:        .res        2                                   ;     where the first does (past the command's own) ...
limit:      .res        2                                   ;     and the end of their room (the rest after it)
dirs:       .res        2                                   ; ($path's words)

.bss
most:       .res        1                                   ; -n's N (0: as many as fit)
count:      .res        1                                   ; How many there are now (256 are run, room or not)
len:        .res        1                                   ; The line's length (LINE_MAX + 1: longer than that)
end:        .res        1                                   ; <> 0: the input's end
found:      .res        1                                   ; <> 0: path is the command's (it has been run)
code:       .res        1                                   ; The last status that wasn't a success: its code ...
msg:        .res        EXIT_MSG_MAX + 1                    ;   and message
line:       .res        256
pathv:      .res        PATH_MAX + 1                        ; $path: its words, a 0 after each, and an empty one

.code
main:
            jsr         tl_start
            stz         most
            and         #F_N
            beq         @cmd
            MOVR        r0, tl_arg                          ; -n's N: 1 or more (255 on: as many as fit)
            jsr         tl_atoi
            bcs         @bad
            lda         tl_num + 1
            ora         tl_num + 2
            ora         tl_num + 3
            bne         :+
            lda         tl_num
            beq         @bad
            sta         most
:
            jsr         tl_next
@cmd:
            lda         (tl_arg)
            bne         :+
@bad:
            jmp         tl_badusage

:
            MOVR        cmd, tl_arg
            jsr         tl_next
            jsr         memory
            jsr         fds
            jsr         owns
            stz         end
            stz         code
            stz         msg
            stz         found
            LDR         tl_iname, tl_s_stdin                ; The lines
            stz         r0
            stz         r0 + 1
            jsr         tl_inopen
@line:
            jsr         get
            lda         len
            beq         @next                               ; (Empty: none)
            jsr         add
@next:
            lda         end
            beq         @line
            lda         count
            beq         :+
            jsr         go
:
            lda         tl_code                             ; The status: 1 for a fault of xargs' own, or the last
            bne         :+                                  ;   command's that had one
            LDR         r0, msg
            lda         code
            beq         :+
            jmp         EXITS

:
            jmp         tl_end

; The memory past the break: block, path, args
memory:
            stz         r0
            stz         r0 + 1
            jsr         BREAK
            MOVR        block, r0
            clc
            lda         block
            adc         #BK_PATH
            sta         path
            lda         block + 1
            adc         #0
            sta         path + 1
            clc
            lda         block
            adc         #<BK_SIZE
            sta         args
            lda         block + 1
            adc         #>BK_SIZE
            sta         args + 1
            clc
            lda         args
            adc         #<ARGS_ROOM
            sta         r0
            lda         args + 1
            adc         #>ARGS_ROOM
            sta         r0 + 1
            jsr         BREAK
            bcc         :+
            jmp         cant

:
            rts

; The program's fds: its input /dev/null (none: closed), the others this one's.  And $path (none: . and /bin)
fds:
            LDR         r0, s_null
            lda         #O_READ
            jsr         OPEN
            bcc         :+
            lda         #$FF
:
            ldy         #BK_MAP + 1
            sta         (block),Y
            lda         #3
            sta         (block)
            lda         #1
            iny
            sta         (block),Y
            inc         a
            iny
            sta         (block),Y
            LDR         r0, s_path
            LDR         r1, pathv
            LDR         r2, PATH_MAX
            stz         r3
            stz         r3 + 1
            lda         #$FF
            jsr         ENV_GET
            bcs         @none
            cpx         #0                                  ; (More than there's room for: what fits)
            bne         :+
            cmp         #PATH_MAX
            bcc         :++
:
            lda         #PATH_MAX - 1
:
            tax
            beq         @none
            stz         pathv,X
            stz         pathv + 1,X
            rts

@none:
            ldx         #s_dirs_end - s_dirs - 1
:
            lda         s_dirs,X
            sta         pathv,X
            dex
            bpl         :-
            rts

; The command's own arguments into args, up to a {} (after: those past it), and the room there is between them
owns:
            MOVR        pos, args
            clc                                             ; limit: the room's end, less the last 0 ...
            lda         args
            adc         #<(ARGS_ROOM - 1)
            sta         limit
            lda         args + 1
            adc         #>(ARGS_ROOM - 1)
            sta         limit + 1
            MOVR        r0, tl_arg                          ;   and less all of them, for a start: do they fit?
            jsr         room
            sec
            lda         limit
            sbc         args
            lda         limit + 1
            sbc         args + 1
            bpl         :+
            lda         #E_TOOBIG
            jmp         cant

:
@arg:
            lda         (tl_arg)
            beq         @end
            cmp         #'{'
            bne         @copy
            ldy         #1
            lda         (tl_arg),Y
            cmp         #'}'
            bne         @copy
            iny
            lda         (tl_arg),Y
            bne         @copy
            jsr         tl_next                             ; ({}: here)
            bra         @end

@copy:
            MOVR        r0, tl_arg
            jsr         put
            jsr         tl_next
            bra         @arg

@end:
            MOVR        after, tl_arg
            MOVR        own, pos
            stz         count
            clc                                             ; The room's end: the rest's bytes, and the last 0, off
            lda         args                                ;   the whole
            adc         #<(ARGS_ROOM - 1)
            sta         limit
            lda         args + 1
            adc         #>(ARGS_ROOM - 1)
            sta         limit + 1
            MOVR        r0, after

; limit less the bytes of the strings from r0 on (each one's 0 too), to the empty one
room:
            lda         (r0)
            beq         @done
@byte:
            lda         limit
            bne         :+
            dec         limit + 1
:
            dec         limit
            lda         (r0)
            inc         r0
            bne         :+
            inc         r0 + 1
:
            cmp         #0
            bne         @byte
            bra         room

@done:
            rts

; The string at r0, its 0 too, into args at pos.  OUT: r0 and pos past it
put:
            lda         (r0)
            sta         (pos)
            inc         pos
            bne         :+
            inc         pos + 1
:
            inc         r0
            bne         :+
            inc         r0 + 1
:
            cmp         #0
            bne         put
            rts

; The next line, without its new line: line, len; end <> 0 if it's the last
get:
            ldx         #0
@byte:
            jsr         tl_getc
            bcs         @eof
            cmp         #LF
            beq         @got
            cpx         #LINE_MAX + 1                       ; (Past what fits: dropped)
            beq         @byte
            sta         line,X
            inx
            bra         @byte

@eof:
            dec         end
@got:
            stx         len
            stz         line,X
            rts

; The line, an argument more: the command's run first if there's no room for it with those there are
add:
            lda         len
            cmp         #LINE_MAX + 1
            bcs         @long
            jsr         fits
            bcs         @put
            lda         count
            beq         @long
            jsr         go
            jsr         fits
            bcs         @put
@long:
            LDR         r0, line                            ; (Too long on its own: said, and left out)
            lda         #E_TOOBIG
            jmp         tl_err

@put:
            LDR         r0, line
            jsr         put
            inc         count
            lda         count
            cmp         most
            beq         go
            rts

; C = 1 if the line fits: pos + len + 1 no more than limit
fits:
            sec
            lda         pos
            adc         len
            sta         r0
            lda         pos + 1
            adc         #0
            sta         r0 + 1
            lda         limit
            cmp         r0
            lda         limit + 1
            sbc         r0 + 1
            rts

; The command run with the arguments there are, and waited for; then none again
go:
            MOVR        r0, after                           ; (Those past the {}, and an empty one)
@rest:
            lda         (r0)
            beq         :+
            jsr         put
            bra         @rest

:
            sta         (pos)
            MOVR        pos, own
            stz         count
            jsr         start
            bcs         cant
            pha                                             ; Its status
            clc
            lda         block
            adc         #BK_MSG
            sta         r0
            lda         block + 1
            adc         #0
            sta         r0 + 1
            pla
            jsr         WAIT
            bcs         @done
            ldy         #BK_MSG
            lda         (block),Y
            bne         @failed
            cpx         #0
            beq         @done
@failed:
            cpx         #0                                  ; (A message alone is no success)
            bne         :+
            inx
:
            stx         code
            ldx         #0
:
            lda         (block),Y
            sta         msg,X
            iny
            inx
            cpx         #EXIT_MSG_MAX + 1
            bne         :-
@done:
            rts

; The command can't be run (.A: why): said, and that's the end
cant:
            pha
            MOVR        r0, cmd
            pla
            jsr         tl_err
            jmp         tl_end

; The command started: as it's named if there's a / in its name or it starts with a ., else from each of $path's
; directories.  OUT: C = 0, .A = its task; or C = 1, .A = the error
start:
            lda         found                               ; (Found before: there)
            bne         @spawn
            lda         (cmd)
            cmp         #'.'
            beq         @as_is
            ldy         #0
:
            lda         (cmd),Y
            beq         @search
            iny
            cmp         #'/'
            bne         :-
@as_is:
            lda         #0
            sta         (path)
            jsr         name
            bcs         @done
            bra         @spawn

@search:
            LDR         dirs, pathv
@dir:
            lda         (dirs)
            beq         @noent
            ldy         #$FF                                ; dir/name
:
            iny
            lda         (dirs),Y
            sta         (path),Y
            bne         :-
            tya                                             ; (The next directory: past its 0)
            sec
            adc         dirs
            sta         dirs
            bcc         :+
            inc         dirs + 1
:
            jsr         name
            bcs         @dir                                ; (Too long: not there)
            jsr         @spawn
            bcc         @done
            cmp         #E_NOENT
            beq         @dir
            sec
            rts

@noent:
            lda         #E_NOENT
            sec
@done:
            rts

@spawn:
            MOVR        r0, path
            MOVR        r1, args
            MOVR        r2, block
            lda         #SPAWN_RUN | RUN_LEND | SPAWN_FDMAP
            jsr         SPAWN
            bcs         :+
            inc         found
            bne         :+
            dec         found
            clc
:
            rts

; The command's name added to path.  OUT: C = 1, .A = E_NAMETOOLONG
name:
            MOVR        tl_pp, path
            MOVR        r0, cmd
            jmp         tl_pcat

.rodata
s_null:     .byte       "/dev/null", 0
s_path:     .byte       "path", 0
s_dirs:     .byte       ".", 0, "/bin", 0, 0
s_dirs_end:
tl_name:    .byte       "xargs", 0
tl_flagset: .byte       "n", 0
tl_usage:   .byte       "xargs [-n N] command [argument ...]", 0

.include "toollib.s"
