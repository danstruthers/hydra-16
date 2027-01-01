; ****************************************************************************
; exec.s - running the tree.  run_cmd runs a command node and sets $status (a program's: its exit message, or its
; code in decimal, or none for 0; true is none, or 0).
;   Redirections change rc's own fds for the command (the old ones kept above CHILD_FDS, put back after), so a
;   program, a built-in, a function and a { } all see them the same way; a program gets rc's fds 0 to
;   CHILD_FDS - 1 (SPAWN_FDMAP), and none of rc's own above them.
;   A program's name without a / is looked for in each of $path's directories: SPAWN of dir/name, the next one on
;   E_NOENT.  A file that isn't a program but starts with #! is a script, Plan 9's way: the program named after the
;   #! runs it, with its path and its arguments (#!/bin/rc).  Before it starts, the variables go to the environment
;   (var.s); and prog, the environment's own (not a variable of rc's): the path it's started from (dir/name, or the
;   name as typed), so a program that starts itself again (the C samples) finds its own file.
;   A pipeline's stages, a background command and `{}'s command run as programs: a simple command's program
;   itself, anything else (a built-in, a function, a { }, an if ...) rc -c with its text.
;   Background tasks are kept (their records waited for as they end: run_bg_reap, before each prompt).
;   rc -c's last command, if it's a simple command whose first word is a program, runs in rc's place (EXEC, Plan 9's
; exec): its task is rc's, so its status is rc's parent's to WAIT for, and no task is spent on an rc that only
; waits.  So does the exec built-in's.  rc's own fds (CHILD_FDS up) are closed first, as a program gets none of them.

.include "rc.inc"

.zeropage
xn:         .res        2                                   ; A node
xw:         .res        2                                   ; A list (a command's words)
xs:         .res        2                                   ; A text's start ...

.bss
xe:         .res        2                                   ;   and end
xt:         .res        1                                   ; A task
xf:         .res        1                                   ; SPAWN's flags
xexec:      .res        1                                   ; <> 0: spawn_r EXECs, in rc's place
exec_now:   .res        1                                   ; <> 0: the line parsed is rc -c's last (rc.s: exec_check) ...
exec_this:  .res        1                                   ;   and a simple command's claim of it (c_simple)
exec_src:   .res        1                                   ; The source rc -c's text is (src), or $FF
xin:        .res        1                                   ; A pipeline stage's input fd ($FF: rc's own) ...
xout:       .res        1                                   ;   its output fd ...
xoutn:      .res        1                                   ;   and which of its fds that is
xpn:        .res        1                                   ; A pipeline's last stage's fd for a pipe made as it starts ($FF: none)
if_failed:  .res        1                                   ; <> 0: the last if's condition was false (if not)
fn_depth:   .res        1
fd_save_fd: .res        SAVE_MAX                            ; Redirections' saved fds: each fd ...
fd_save_to: .res        SAVE_MAX                            ;   and where it went ($FF: it was closed)
fd_save_depth: .res     1
high_used:  .res        16                                  ; rc's fds from RC_FD_HIGH: <> 0 in use (2: a pipe's end)
pipe_tasks: .res        16                                  ; A pipeline's stages' tasks
pipe_n:     .res        1
pipe_bad:   .res        1                                   ; <> 0: the last stage started, or not, didn't
rr_err:     .res        1                                   ; redir_restore's: the error a CLOSE gave (0: none)
bg_tasks:   .res        16                                  ; Background tasks not yet waited for ($FF: none)
msgbuf:     .res        32                                  ; An exit message
pathbuf:    .res        PATH_MAX + 1
fdmap:      .res        CHILD_FDS + 1                       ; SPAWN's map: rc's fds 0 to CHILD_FDS - 1
bang:       .res        BANG_MAX + 1                        ; A script's first line (#!, its interpreter)

.code

; Node xn's word at .Y: .A/.X
.macro FIELD    off
            ldy         #off
            jsr         field
.endmacro

; The map, and nothing saved or running in the background (rc.s, as it starts)
exec_init:
            lda         #$FF                                ; (No rc -c yet)
            sta         exec_src
            stz         exec_now
            stz         exec_this
            stz         xexec
            ldx         #CHILD_FDS - 1
:
            txa
            sta         fdmap + 1,X
            dex
            bpl         :-
            lda         #CHILD_FDS
            sta         fdmap
            ldx         #15
            lda         #$FF
:
            sta         bg_tasks,X
            stz         high_used,X
            dex
            bpl         :-
            stz         fd_save_depth
            stz         fn_depth
            rts

; ****************************************************************************
; The command node .A/.X run (0: nothing)
run_cmd:
            sta         xn
            stx         xn + 1
            ora         xn + 1
            beq         @done
            lda         interrupted                         ; (A note came: back to the prompt)
            beq         :+
            jmp         rc_abort
:
            lda         (xn)
            cmp         #C_SIMPLE                           ; (rc -c's last line: only a simple command runs
            beq         :+                                  ;   in rc's place, its sequence's last, not one
            cmp         #C_SEQ                              ;   inside another)
            beq         :+
            stz         exec_now
:
            asl
            tax
            jmp         (run_vec - 2,X)

@done:
            rts

; xn's word at .Y: .A/.X
field:
            lda         (xn),Y
            pha
            iny
            lda         (xn),Y
            tax
            pla
            rts

; C_SEQ: each in turn
c_seq:
            lda         exec_now                            ; (rc -c's last line: for its last command)
            stz         exec_now
            pha
            PUSHW       xn
@cmd:
            FIELD       3                                   ; The last?  rc -c's last line's runs in rc's place
            cpx         #0
            bne         :+
            cmp         #0
            bne         :+
            tsx
            lda         $0103,X
            sta         exec_now
:
            FIELD       1
            jsr         run_cmd
            tsx                                             ; (The node: under us)
            lda         $0102,X
            sta         xn
            lda         $0101,X
            sta         xn + 1
            FIELD       3
            sta         xn
            stx         xn + 1
            tsx
            lda         xn
            sta         $0102,X
            lda         xn + 1
            sta         $0101,X
            ora         xn
            bne         @cmd
            pla
            pla
            pla
            rts

; C_AND, C_OR: the second if the first was true (&&) or false (||)
c_and:
            clc
            bra         andor

c_or:
            sec
andor:
            php
            PUSHW       xn
            FIELD       1
            jsr         run_cmd
            PULLW       xn
            jsr         rc_true                             ; (C = 0: true)
            ror         a                                   ; (Bit 7: false)
            plp
            ror         a                                   ; (Bit 7: ||; bit 6: false)
            and         #$C0
            beq         @second                             ; (&&, true)
            cmp         #$C0
            beq         @second                             ; (||, false)
            rts

@second:
            FIELD       3
            jmp         run_cmd

; C_NOT: the command, its status turned over
c_not:
            FIELD       1
            jsr         run_cmd
            jsr         rc_true
            bcs         :+
            LDR         p1, s_one                           ; True: false now
            lda         #1
            jmp         status_word
:
            lda         #0                                  ; False: true now
            jmp         status_word

; C_BRACE: its body, with its redirections
c_brace:
            lda         fd_save_depth
            pha
            PUSHW       xn
            FIELD       3
            jsr         redir_apply
            PULLW       xn
            bcs         @failed
            FIELD       1
            jsr         run_cmd
@failed:
            pla
            jmp         redir_restore

; C_IF: the command, if the condition is true
c_if:
            PUSHW       xn
            FIELD       1
            jsr         run_cond
            PULLW       xn
            lda         #1
            sta         if_failed
            bcs         @done
            stz         if_failed
            FIELD       3
            jsr         run_cmd
            stz         if_failed
@done:
            rts

; A condition run (its node .A/.X).  OUT: C = 0: true.  None is true: if(), and while(), which goes round for ever,
; as Plan 9's rc has it (a note still ends that, even with nothing in its body)
run_cond:
            sta         t0
            txa
            ora         t0
            beq         @none
            lda         t0
            jsr         run_cmd
            jmp         rc_true

@none:
            lda         interrupted
            beq         :+
            jmp         rc_abort
:
            clc
            rts

; C_IFNOT: the command, if the last if's condition was false
c_ifnot:
            lda         if_failed
            beq         :+
            stz         if_failed
            FIELD       1
            jmp         run_cmd
:
            rts

; C_WHILE: the body while the condition is true (the arena back to here each time)
c_while:
            jsr         arena_mark
            pha
            phx
            PUSHW       xn
@loop:
            tsx
            lda         $0102,X
            sta         xn
            lda         $0101,X
            sta         xn + 1
            FIELD       1
            jsr         run_cond
            bcs         @done
            tsx
            lda         $0102,X
            sta         xn
            lda         $0101,X
            sta         xn + 1
            FIELD       3
            jsr         run_cmd
            tsx
            lda         $0104,X
            pha
            lda         $0103,X
            tax
            pla
            jsr         arena_release
            bra         @loop

@done:
            PULLW       xn
            plx
            pla
            jsr         arena_release
            lda         #0                                  ; (Its status: true)
            jmp         status_word

; C_FOR: the body once for each word of the list (or $*), the variable set to it
c_for:
            ldy         #7
            lda         (xn),Y
            bne         @list
            LDR         p1, s_star
            lda         #1
            jsr         var_get
            jsr         list_dup
            bra         @go

@list:
            PUSHW       xn
            FIELD       3
            jsr         expand_list
            sta         xw
            stx         xw + 1
            PULLW       xn
            lda         xw
            ldx         xw + 1
@go:
            sta         xw
            stx         xw + 1
            PUSHW       xn
            FIELD       1                                   ; The name
            jsr         expand_one
            sta         xs                                  ; (xs: the name's list)
            stx         xs + 1
            PULLW       xn
            jsr         arena_mark
            pha
            phx
            PUSHW       xn
            PUSHW       xs
@word:
            lda         (xw)
            cmp         #LIST_END
            beq         @done
            tsx                                             ; The variable = the word
            lda         $0102,X
            sta         xs
            lda         $0101,X
            sta         xs + 1
            clc
            lda         xs
            adc         #1
            sta         p1
            lda         xs + 1
            adc         #0
            sta         p1 + 1
            PUSHW       xw
            clc
            lda         xw
            adc         #1
            sta         p2
            lda         xw + 1
            adc         #0
            sta         p2 + 1
            lda         (xw)
            tax
            lda         (xs)
            jsr         var_set_word
            tsx                                             ; The body
            lda         $0106,X
            sta         xn
            lda         $0105,X
            sta         xn + 1
            FIELD       5
            jsr         run_cmd
            PULLW       xw
            tsx
            lda         $0106,X
            pha
            lda         $0105,X
            tax
            pla
            jsr         arena_release
            lda         xw
            ldx         xw + 1
            jsr         list_next
            sta         xw
            stx         xw + 1
            bra         @word

@done:
            pla
            pla
            pla
            pla
            plx
            pla
            jmp         arena_release

; C_SWITCH: the commands after the first case whose patterns match the subject, to the next case
c_switch:
            PUSHW       xn
            FIELD       1
            jsr         expand_one
            sta         xs                                  ; (xs: the subject)
            stx         xs + 1
            PULLW       xn
            FIELD       3                                   ; The body: its C_SEQ list
            sta         xn
            stx         xn + 1
@find:
            lda         xn
            ora         xn + 1
            beq         @done
            FIELD       1                                   ; A case?
            sta         p0
            stx         p0 + 1
            lda         (p0)
            cmp         #C_CASE
            bne         @skip
            PUSHW       xn
            PUSHW       xs
            ldy         #1
            lda         (p0),Y
            tax
            iny
            lda         (p0),Y
            pha
            txa
            plx
            jsr         expand_raw_list                     ; (Its patterns: markers kept)
            sta         xw
            stx         xw + 1
            PULLW       xs
            jsr         any_match
            PULLW       xn
            bcc         @run
@skip:
            FIELD       3
            sta         xn
            stx         xn + 1
            bra         @find

@run:                                                       ; The commands after it, to the next case
            FIELD       3
            sta         xn
            stx         xn + 1
            ora         xn + 1
            beq         @done
            FIELD       1
            sta         p0
            stx         p0 + 1
            lda         (p0)
            cmp         #C_CASE
            beq         @done
            PUSHW       xn
            lda         p0
            ldx         p0 + 1
            jsr         run_cmd
            PULLW       xn
            bra         @run

@done:
            rts

; C_CASE outside a switch: nothing
c_case:
            rts

; C_MATCH: ~ subject patterns: true if a word of the subject matches one of the patterns
c_match:
            PUSHW       xn
            FIELD       1
            jsr         expand_one
            sta         xs
            stx         xs + 1
            PULLW       xn
            PUSHW       xs
            FIELD       3
            jsr         expand_raw_list
            sta         xw
            stx         xw + 1
            PULLW       xs
            jsr         any_match
            lda         #0
            bcc         :+
            LDR         p1, s_one
            lda         #1
:
            jmp         status_word

; C = 0 if a word of list xs matches a pattern of list xw
any_match:
            MOVR        p3, xs
@subject:
            lda         (p3)
            cmp         #LIST_END
            beq         @no
            MOVR        p0, xw
@pattern:
            lda         (p0)
            cmp         #LIST_END
            beq         @nextsub
            jsr         p0_name
            clc
            lda         p3
            adc         #1
            sta         p2
            lda         p3 + 1
            adc         #0
            sta         p2 + 1
            PUSHW       p0
            PUSHW       p3
            lda         (p3)
            tax
            lda         (p0)
            jsr         match
            PULLW       p3
            PULLW       p0
            bcc         @yes
            lda         p0
            ldx         p0 + 1
            jsr         list_next
            sta         p0
            stx         p0 + 1
            bra         @pattern

@nextsub:
            lda         p3
            ldx         p3 + 1
            jsr         list_next
            sta         p3
            stx         p3 + 1
            bra         @subject

@no:
            sec
@yes:
            rts

; C_FN: each name a function, the body's text
c_fn:
            PUSHW       xn
            FIELD       1
            jsr         expand_one_list
            sta         xw
            stx         xw + 1
            PULLW       xn
            FIELD       3                                   ; p2: the text; xs: its length
            sta         p2
            stx         p2 + 1
            FIELD       5
            sec
            sbc         p2
            sta         xs
            txa
            sbc         p2 + 1
            sta         xs + 1
@name:
            lda         (xw)
            cmp         #LIST_END
            beq         @done
            jsr         xw_name
            PUSHW       p2
            lda         (xw)
            ldx         xs
            ldy         xs + 1
            jsr         fn_set
            PULLW       p2
            lda         xw
            ldx         xw + 1
            jsr         list_next
            sta         xw
            stx         xw + 1
            bra         @name

@done:
            lda         #0
            jmp         status_word

; C_FNDEL: each name's function removed
c_fndel:
            FIELD       1
            jsr         expand_one_list
            sta         xw
            stx         xw + 1
@name:
            lda         (xw)
            cmp         #LIST_END
            beq         @done
            jsr         xw_name
            lda         (xw)
            jsr         fn_del
            lda         xw
            ldx         xw + 1
            jsr         list_next
            sta         xw
            stx         xw + 1
            bra         @name

@done:
            lda         #0
            jmp         status_word

; C_BG: the command as a program, in a note group of its own, not waited for: $apid its task
c_bg:
            FIELD       3
            sta         xs
            stx         xs + 1
            FIELD       5
            sta         xe
            stx         xe + 1
            FIELD       1
            ldy         #SPAWN_NEWGROUP
            sty         xf
            jsr         spawn_stage
            bcs         @failed
            sta         xt
            ldx         #15                                 ; Kept, to be waited for
:
            lda         bg_tasks,X
            cmp         #$FF
            beq         :+
            dex
            bpl         :-
            bra         @apid
:
            lda         xt
            sta         bg_tasks,X
@apid:
            lda         xt
            sta         num
            stz         num + 1
            LDR         p1, msgbuf
            jsr         rc_number
            tax
            LDR         p2, msgbuf
            LDR         p1, s_apid
            lda         #4
            jsr         var_set_word
            lda         #0
            jmp         status_word

@failed:
            jmp         status_error

; ****************************************************************************
; C_SIMPLE: its words expanded; none: its assignments made (and its redirections done); else, its assignments for
; it alone, its redirections, then the function, built-in or program its first word names
c_simple:
            lda         exec_now                            ; (rc -c's last: this one's, not its words')
            sta         exec_this
            stz         exec_now
            jsr         arena_mark
            pha
            phx
            lda         fd_save_depth
            pha
            ldy         #1                                  ; Words?  (Then its assignments are for it alone: made
            lda         (xn),Y                              ;   first, so its words see them)
            iny
            ora         (xn),Y
            bne         @command
            PUSHW       xn                                  ; No words: the assignments, for good
            FIELD       5
            jsr         assign
            PULLW       xn
            FIELD       3
            jsr         redir_apply
            lda         #0
            bcs         @end
            jsr         status_word
            bra         @end

@command:
            jsr         var_local_mark                      ; Its assignments: for it alone
            pha
            PUSHW       xn
            FIELD       5
            jsr         local_set
            PULLW       xn
            PUSHW       xn                                  ; Its words
            FIELD       1
            jsr         expand_list
            sta         xw
            stx         xw + 1
            PULLW       xn
            lda         (xw)                                ; (None, after all: nothing to run)
            cmp         #LIST_END
            sec
            beq         @locals
            PUSHW       xw
            PUSHW       xn
            FIELD       3
            jsr         redir_apply
            PULLW       xn
            PULLW       xw
            bcs         @locals
            jsr         run_words                           ; (xw: the words)
@locals:
            pla
            jsr         var_local_restore
@end:
            pla                                             ; (Its redirections undone)
            jsr         redir_restore
            plx
            pla
            jmp         arena_release

; p1 = the text of the word at xw, or at p0 (past its length)
xw_name:
            clc
            lda         xw
            adc         #1
            sta         p1
            lda         xw + 1
            adc         #0
            sta         p1 + 1
            rts

p0_name:
            clc
            lda         p0
            adc         #1
            sta         p1
            lda         p0 + 1
            adc         #0
            sta         p1 + 1
            rts

; The words xw run: a function, a built-in, or a program (waited for)
run_words:
            jsr         xw_name                             ; A function?
            lda         (xw)
            jsr         var_fn
            bcs         :+
            jmp         call_fn
:
            lda         (xw)                                ; (Its name's length again)
            jsr         builtin_find
            bcs         :+
            jmp         builtin_run
:
; Xw's words a program, waited for
run_prog:
            lda         exec_this                           ; (rc -c's last: in rc's place)
            sta         xexec
            stz         exec_this
            lda         #SPAWN_RUN | RUN_LEND               ; (A bank program: run in rc's task, kept)
            sta         xf
            lda         xw
            ldx         xw + 1
            jsr         spawn_path
            stz         xexec
            bcs         status_error2
            jmp         wait_child

; (status_error, for a branch)
status_error2:
            jmp         status_error

; Assignments (a list: +0 the next, +2 the name, +4 the value) made: each variable set
assign:
            sta         xn
            stx         xn + 1
@one:
            lda         xn
            ora         xn + 1
            beq         @done
            PUSHW       xn
            FIELD       4                                   ; The value: a list, globbed
            jsr         expand_word_list
            sta         p2
            stx         p2 + 1
            PUSHW       p2
            tsx
            lda         $0104,X
            sta         xn
            lda         $0103,X
            sta         xn + 1
            FIELD       2                                   ; The name
            jsr         expand_one
            sta         p0
            stx         p0 + 1
            PULLW       p2
            jsr         p0_name
            lda         (p0)
            jsr         var_set
            PULLW       xn
            FIELD       0
            sta         xn
            stx         xn + 1
            bra         @one

@done:
            rts

; The word node .A/.X expanded and globbed (an assignment's value): .A/.X
expand_word_list:
            pha                                             ; (As a word list of one: a cell on the stack's
            phx                                             ;   copy, in the arena)
            lda         #4
            ldx         #0
            jsr         arena_alloc
            sta         p0
            stx         p0 + 1
            ldy         #3
            pla
            sta         (p0),Y
            dey
            pla
            sta         (p0),Y
            lda         #0
            dey
            sta         (p0),Y
            dey
            sta         (p0),Y
            lda         p0
            ldx         p0 + 1
            jmp         expand_list

; Assignments for one command (the list .A/.X): each variable's value kept (var.s: var_local_save, undone by
; var_local_restore back to a mark), and set
local_set:
            sta         xn
            stx         xn + 1
@one:
            lda         xn
            ora         xn + 1
            beq         @done
            PUSHW       xn
            FIELD       4                                   ; The value
            jsr         expand_word_list
            sta         p2
            stx         p2 + 1
            tsx
            lda         $0102,X
            sta         xn
            lda         $0101,X
            sta         xn + 1
            PUSHW       p2
            FIELD       2                                   ; The name
            jsr         expand_one
            sta         p0
            stx         p0 + 1
            jsr         p0_name
            lda         (p0)
            jsr         var_local_save
            PULLW       p2
            jsr         var_local_set
            PULLW       xn
            FIELD       0
            sta         xn
            stx         xn + 1
            bra         @one

@done:
            rts

; ****************************************************************************
; Programs

; The words .A/.X run as a program (SPAWN with xf's flags, and the map): its name without a /, from each of
; $path's directories.  OUT: C = 0, .A = its task; or C = 1, .A = the error (E_NOENT: not found)
spawn_path:
            sta         xw
            stx         xw + 1
            jsr         var_export
            jsr         args_block                          ; (p2: its arguments)
            bcs         @done                               ; (One it can't have: said)
            ldy         #1                                  ; A / in it, or a . first?  As it is
            lda         (xw),Y
            cmp         #'.'
            beq         @as_is
            lda         (xw)
            tax
:
            lda         (xw),Y
            cmp         #'/'
            beq         @as_is
            iny
            dex
            bne         :-
            LDR         p1, s_path                          ; Each of $path's
            lda         #4
            jsr         var_get
            sta         p3
            stx         p3 + 1
@dir:
            lda         (p3)
            cmp         #LIST_END
            beq         @noent
            ldx         #0                                  ; dir/name
            tay
            beq         :++
            ldy         #1
:
            lda         (p3),Y
            jsr         pput
            iny
            tya
            dec         a
            cmp         (p3)
            bne         :-
:
            lda         #'/'
            jsr         pput
            jsr         name_put
            bcs         @next
            jsr         prog_set                            ; (prog: the path, in its environment)
            jsr         spawn_it
            bcc         @done
            cmp         #E_NOENT
            bne         @fail
@next:
            lda         p3
            ldx         p3 + 1
            jsr         list_next
            sta         p3
            stx         p3 + 1
            bra         @dir

@as_is:
            ldx         #0
            jsr         name_put
            bcs         @noent
            jsr         prog_set
            bra         spawn_it

@noent:
            lda         #E_NOENT
@fail:
            sec
@done:
            rts

; prog = pathbuf (.X bytes) in the environment (the program's copy of rc's): the path it's started from.  (Not a
; variable of rc's: the bank has no room for that.)  A full environment: not said
prog_set:
            LDR         r0, s_prog
            LDR         r1, pathbuf
            stx         r2
            stz         r2 + 1
            stz         r3
            stz         r3 + 1
            lda         #$FF
            jmp         ENV_PUT

; The name (xw's first word) into pathbuf from .X, ended.  OUT: C = 1: too long
name_put:
            lda         (xw)
            beq         :++
            ldy         #1
:
            lda         (xw),Y
            jsr         pput
            iny
            tya
            dec         a
            cmp         (xw)
            bne         :-
:
            cpx         #PATH_MAX + 1
            bcs         @long
            stz         pathbuf,X
            clc
            rts

@long:
            sec
            rts

; .A into pathbuf at .X (past its PATH_MAX + 1 bytes: dropped; name_put says so).  Keeps .Y
pput:
            cpx         #PATH_MAX + 1
            bcs         :+
            sta         pathbuf,X
            inx
:
            rts

; SPAWN of pathbuf, its arguments p2, xf's flags and the map; a file that isn't a program, a script (script).  OUT:
; C = 0, .A = the task; or C = 1, .A
spawn_it:
            LDR         r0, pathbuf
            MOVR        r1, p2
            jsr         spawn_r
            bcc         @done
            cmp         #E_NOEXEC
            beq         script
            sec
@done:
            rts

; SPAWN of r0, its arguments r1, xf's flags and the map; or with xexec, EXEC (exec_r).  OUT: as SPAWN
spawn_r:
            lda         xexec
            bne         exec_r
            LDR         r2, fdmap
            lda         xf
            ora         #SPAWN_FDMAP
            jmp         SPAWN

; EXEC of r0, its arguments r1, in rc's place: rc's own fds (CHILD_FDS up) closed first.  OUT: only if it fails, as
; EXEC's
exec_r:
            lda         r0                                  ; (r0, r1 kept round the closes)
            pha
            lda         r0 + 1
            pha
            lda         r1
            pha
            lda         r1 + 1
            pha
            jsr         tell_cwd
            lda         #CHILD_FDS
:
            pha
            jsr         CLOSE
            pla
            inc         a
            cmp         #FD_MAX
            bne         :-
            pla
            sta         r1 + 1
            pla
            sta         r1
            pla
            sta         r0 + 1
            pla
            sta         r0
            jmp         EXEC

; Pathbuf, which isn't a program: a script if it starts with #! (Plan 9's), the program named after it (up to a
; space or the line's end) run with pathbuf and p2's arguments after it.  OUT: as SPAWN (E_NOEXEC: not a script)
script:
            LDR         r0, pathbuf
            lda         #O_READ
            jsr         OPEN
            bcs         @noexec
            sta         xt
            LDR         r0, bang                            ; Its first bytes
            LDR         r1, BANG_MAX
            lda         xt
            jsr         READ
            php
            pha
            lda         xt
            jsr         CLOSE
            pla
            plp
            bcs         @noexec
            tax
            stz         bang,X
            lda         bang                                ; #!?
            cmp         #'#'
            bne         @noexec
            lda         bang + 1
            cmp         #'!'
            bne         @noexec
            ldx         #2                                  ; Its interpreter: to a space or the line's end
:
            lda         bang,X
            beq         :+
            cmp         #' '
            beq         :+
            cmp         #CR
            beq         :+
            cmp         #LF
            beq         :+
            inx
            bra         :-
:
            cpx         #3
            bcc         @noexec                             ; (None named)
            stz         bang,X
            jsr         script_args
            LDR         r0, bang + 2
            MOVR        r1, p2
            jmp         spawn_r

@noexec:
            lda         #E_NOEXEC
            sec
            rts

; p2: a script's interpreter's arguments, in the arena: pathbuf (the script), then p2's (the script's own)
script_args:
            MOVR        p0, p2
            jsr         arena_mark
            sta         p2
            stx         p2 + 1
            ldy         #0
:
            lda         pathbuf,Y                           ; The script's path, and its 0
            jsr         aput
            iny
            cmp         #0
            bne         :-
            lda         (p0)                                ; Then its own, to the empty one that ends them
            beq         @end
@byte:
            lda         (p0)
            jsr         aput
            inc         p0
            bne         :+
            inc         p0 + 1
:
            cmp         #0
            bne         @byte
            lda         (p0)
            bne         @byte
@end:
            lda         #0
            bra         aput

; p2: the words of xw after the first, as SPAWN's arguments (each with its 0; a 0 after them), in the arena.  An empty
; word would be their end, the ones after it lost: said, $status set, and C = 1, .A = 0
args_block:
            jsr         arena_mark
            sta         p2
            stx         p2 + 1
            lda         xw
            ldx         xw + 1
            jsr         list_next                           ; (Past the name)
            sta         p0
            stx         p0 + 1
@word:
            lda         (p0)
            cmp         #LIST_END
            beq         @end
            tay
            beq         @empty
            ldy         #1
:
            lda         (p0),Y
            jsr         aput
            iny
            tya
            dec         a
            cmp         (p0)
            bne         :-
            lda         #0
            jsr         aput
            lda         p0
            ldx         p0 + 1
            jsr         list_next
            sta         p0
            stx         p0 + 1
            bra         @word

@empty:
            jsr         say_name
            LDR         r0, s_empty
            jsr         rc_say2
            LDR         p1, s_empty
            lda         #s_empty_end - s_empty - 1
            jsr         status_word
            lda         #0
            sec
            rts

@end:
            lda         #0                                  ; (The empty one that ends them)
; .A onto the arguments (a byte of the arena; as many as there's room for: a program run in rc's task has them there,
; and SPAWN and EXEC say it if they're too long for a task of its own: E_TOOBIG).  Keeps .A, .Y
aput:
            phy
            pha
            lda         #1
            ldx         #0
            jsr         arena_alloc
            sta         p1
            stx         p1 + 1
            pla
            sta         (p1)
            ply
            rts

; The child .A waited for: $status its exit (a note ending the wait: waited for again)
wait_child:
            jsr         wait_task
            bcc         :+
            bra         status_error
:
            lda         msgbuf                              ; Its message, or its code
            beq         @code
            LDR         p0, msgbuf
            LDR         p1, msgbuf
            jsr         str_len                             ; (After the LDRs: they'd lose .A)
            bra         status_word

@code:
            txa
            beq         status_word                         ; (0: true, no status)
            sta         num
            stz         num + 1
            LDR         p1, msgbuf
            jsr         rc_number
            bra         status_word

; Task .A waited for (again, if a note cut the wait short).  OUT: WAIT's (msgbuf its message; C = 1: an error)
wait_task:
            sta         xt
@wait:
            LDR         r0, msgbuf
            lda         xt
            jsr         WAIT
            bcc         @done
            cmp         #E_INTR
            beq         @wait
            sec
@done:
            rts

; $status = the word .A bytes at p1 (none: .A = 0: the empty list)
status_word:
            tax
            beq         @empty
            MOVR        p2, p1
            LDR         p1, s_status
            lda         #6
            jmp         var_set_word

@empty:
            LDR         p2, empty
            LDR         p1, s_status
            lda         #6
            jmp         var_set

; $status = error .A's text (and said, on fd 2: "rc: name: text"); .A = 0: one that's been said, its $status set.
; E_TOOBIG is the arguments' (SPAWN's, EXEC's): "args too long"
status_error:
            tax
            beq         status_said
            pha
            jsr         say_name
            LDR         r0, msgbuf
            pla
            pha
            jsr         ERRSTR
            LDR         p1, msgbuf
            pla
            cmp         #E_TOOBIG
            bne         :+
            LDR         p1, s_args
:
            MOVR        r0, p1
            jsr         rc_say2
            MOVR        p0, p1
            jsr         str_len
            bra         status_word

status_said:
            rts

; "rc: " and xw's first word and ": ", on fd 2
say_name:
            LDR         r0, s_rc_colon
            jsr         out2s
            lda         (xw)
            beq         :++
            ldy         #1
:
            lda         (xw),Y
            jsr         out2
            iny
            tya
            dec         a
            cmp         (xw)
            bne         :-
:
            LDR         r0, s_colon
            jmp         out2s

; ****************************************************************************
; Pipelines, background commands, backquotes: commands as programs

; A stage: the command node .A/.X (its text xs to xe) started as a program, with xf's flags.  A simple command's
; first word a program: that program (its assignments and redirections for it); anything else: rc -c and its text.
; OUT: C = 0, .A = its task; or C = 1, .A = the error (0: one already said)
spawn_stage:
            sta         xn
            stx         xn + 1
            lda         (xn)
            cmp         #C_SIMPLE
            beq         :+
            jmp         spawn_rc
:
            jsr         arena_mark
            pha
            phx
            lda         fd_save_depth
            pha
            jsr         var_local_mark
            pha
            PUSHW       xn
            FIELD       1
            jsr         expand_list
            sta         xw
            stx         xw + 1
            PULLW       xn
            lda         (xw)                                ; (No words: rc does it)
            cmp         #LIST_END
            beq         @undo
            jsr         xw_name                             ; A function or a built-in: rc does it
            lda         (xw)
            jsr         var_fn
            bcc         @undo
            lda         (xw)
            jsr         builtin_find
            bcc         @undo
            PUSHW       xw                                  ; A program
            PUSHW       xn
            FIELD       5
            jsr         local_set
            PULLW       xn
            FIELD       3
            jsr         redir_apply
            PULLW       xw
            lda         #0
            bcs         @back
            lda         xw
            ldx         xw + 1
            jsr         spawn_path
@back:
            sta         ss_a                                ; (Its task, or its error, and C: kept)
            php
            pla
            sta         ss_p
            pla
            jsr         var_local_restore
            pla
            jsr         redir_restore
            plx
            pla
            jsr         arena_release
            lda         ss_p
            pha
            lda         ss_a
            plp
            rts

@undo:
            pla                                             ; (Nothing run here)
            pla
            plx
            pla
            jsr         arena_release
            ; (Falls into spawn_rc)

; The command text xs to xe run as rc -c TEXT (with xf's flags).  OUT: C = 0, .A = the task; or C = 1, .A
spawn_rc:
            jsr         var_export
            jsr         text_word
            jsr         arena_mark                          ; Its arguments: -c, the text
            sta         p2
            stx         p2 + 1
            lda         #'-'
            jsr         aput
            lda         #'c'
            jsr         aput
            lda         #0
            jsr         aput
            MOVR        p0, xs
@text:
            lda         p0
            cmp         xe
            lda         p0 + 1
            sbc         xe + 1
            bcs         @end
            lda         (p0)
            jsr         aput
            inc         p0
            bne         @text
            inc         p0 + 1
            bra         @text

@end:
            lda         #0
            jsr         aput
            jsr         aput
            LDR         r0, s_rcpath
            MOVR        r1, p2
            LDR         r2, fdmap
            lda         xf
            ora         #SPAWN_FDMAP
            jmp         SPAWN

NAME_SAID       = 24            ; Its characters, at most

; xw = one word, the text's first (xs, to a blank, a ; or a line's end): what an error's said of (say_name)
text_word:
            jsr         arena_mark
            sta         xw
            stx         xw + 1
            jsr         aput                                ; (Its length: below)
            MOVR        p0, xs
            ldy         #0
@char:
            lda         p0
            cmp         xe
            lda         p0 + 1
            sbc         xe + 1
            bcs         @end
            lda         (p0)
            cmp         #' ' + 1
            bcc         @end
            cmp         #';'
            beq         @end
            jsr         aput
            iny
            cpy         #NAME_SAID
            beq         @end
            inc         p0
            bne         @char
            inc         p0 + 1
            bra         @char
@end:
            tya
            sta         (xw)
            rts

; C_PIPE: each stage started (left to right, each's output the next one's input), then each waited for:
; $status the last one's (if that one couldn't start, why).  A pipe is made only as the stage that writes it starts,
; and its ends are closed as soon as the stages that use them have them: so rc holds three pipe ends at most, however
; many stages there are
c_pipe:
            stz         pipe_n
            lda         #$FF
            sta         xin
            sta         xpn
            lda         xn
            ldx         xn + 1
            jsr         pipe_start
            ldx         #0                                  ; Each waited for, in turn
@wait:
            cpx         pipe_n
            beq         @done
            phx
            lda         pipe_tasks,X
            ldy         pipe_bad
            bne         :+
            jsr         wait_child
            bra         :++
:
            jsr         wait_task                           ; (The last didn't start: $status is that)
:
            plx
            inx
            bra         @wait

@done:
            stz         pipe_n
            rts

; The pipe node .A/.X's stages started.  Their input is xin (a pipe's read end, or $FF: rc's own), which becomes
; the next stage's as each starts; the last one's output is a pipe made for it, as its fd xpn, or rc's own (xpn $FF)
pipe_start:
            sta         xn
            stx         xn + 1
            lda         (xn)
            cmp         #C_PIPE
            bne         @stage
            PUSHW       xn
            lda         xpn                                 ; (The right's output: this one's)
            pha
            ldy         #5                                  ; The left: into a pipe (as its fd)
            lda         (xn),Y
            sta         xpn
            ldy         #6                                  ; (Its text)
            jsr         stage_text
            FIELD       1
            jsr         pipe_start
            pla
            sta         xpn
            PULLW       xn
            ldy         #10                                 ; The right: from that pipe, into our output
            jsr         stage_text
            FIELD       3
            bra         pipe_start

@stage:
            lda         xin                                 ; One stage (its text was set by the caller): its input,
            pha                                             ;   closed once it has it
            lda         #$FF
            pha                                             ; (Its pipe's read end, the next stage's input: none yet)
            pha                                             ; (and its write end)
            sta         xout
            lda         xpn
            sta         xoutn
            bmi         @run
            jsr         PIPE                                ; Its output a pipe: its ends kept above the children's fds
            bcc         :+
            jsr         status_error
            jmp         rc_abort                            ; (No pipe: the stages started are waited for there)
:
            phx
            jsr         high_tmp
            tsx
            sta         $0103,X                             ; (The read end)
            pla
            jsr         high_tmp
            tsx
            sta         $0101,X                             ; (The write end)
            sta         xout
@run:
            jsr         stage
            pla                                             ; The write end closed: the stage has it
            jsr         pipe_close
            pla                                             ; The read end: the next stage's input
            tax
            pla                                             ; The input it had closed: the stage has that too
            stx         xin
pipe_close:
            cmp         #$FF
            beq         :+
            jmp         high_close
:
            rts

; xs, xe = the text of a stage: the four bytes at xn's field .Y
stage_text:
            lda         (xn),Y
            sta         xs
            iny
            lda         (xn),Y
            sta         xs + 1
            iny
            lda         (xn),Y
            sta         xe
            iny
            lda         (xn),Y
            sta         xe + 1
            rts

; A pipeline cut short (rc_abort's): its pipes' ends closed, so the stages that started see their ends, and those
; stages waited for (their statuses dropped), so no task is left for good
pipe_reap:
            ldx         #RC_FD_HIGH
@fd:
            lda         high_used,X
            cmp         #2
            bne         :+
            phx
            txa
            jsr         high_close
            plx
:
            inx
            cpx         #FD_MAX
            bne         @fd
@task:
            ldx         pipe_n
            beq         @done
            dec         pipe_n
            lda         pipe_tasks - 1,X
            jsr         wait_task
            bra         @task

@done:
            rts

; One stage (xn) started: rc's fd 0 its input xin, its fd xoutn its output xout, for the moment
stage:
            lda         fd_save_depth
            pha
            lda         xin
            cmp         #$FF
            beq         :+
            ldx         #0
            jsr         redir_dup                           ; (Fd 0 = xin, the old one saved)
:
            lda         xout
            cmp         #$FF
            beq         :+
            ldx         xoutn
            jsr         redir_dup
:
            stz         xf
            lda         xn
            ldx         xn + 1
            jsr         spawn_stage
            tax
            pla
            php
            phx
            jsr         redir_restore
            plx
            plp
            bcs         @failed
            txa
            ldx         pipe_n
            sta         pipe_tasks,X
            inc         pipe_n
            stz         pipe_bad
            rts

@failed:
            lda         #1
            sta         pipe_bad
            txa
            jmp         status_error

; `{cmd}: its output read (wa: in the arena, num its bytes): the command (node .A/.X: W_BQ) started with fd 1 a
; pipe's write end, the pipe read to its end, the command waited for
run_capture:
            sta         xn
            stx         xn + 1
            ldy         #3
            jsr         stage_text
            jsr         PIPE
            bcc         :+
            jmp         status_error
:
            phx
            jsr         high_tmp
            sta         t1
            pla
            jsr         high_tmp                            ; (The write end)
            pha
            lda         t1
            pha
            lda         fd_save_depth
            pha
            tsx
            lda         $0103,X
            ldx         #1
            jsr         redir_dup
            stz         xf
            FIELD       1
            jsr         spawn_stage
            sta         xt
            php
            pla
            sta         ss_p                                ; (Its C)
            pla
            jsr         redir_restore
            pla                                             ; (The read end)
            sta         rd_fd
            pla                                             ; The write end closed: the end comes as the child's
            jsr         high_close                          ;   goes
            lda         ss_p
            pha
            plp
            bcc         :+
            lda         rd_fd
            jsr         high_close
            lda         xt
            jsr         status_error
            stz         num                                 ; (Nothing read)
            stz         num + 1
            MOVR        wa, ap
            rts
:
            jsr         arena_mark                          ; Read to its end, into the arena
            sta         wa_out
            stx         wa_out + 1
            stz         num
            stz         num + 1
            lda         rd_fd
            pha
@read:
            lda         #<256
            ldx         #>256
            jsr         arena_alloc
            sta         r0
            stx         r0 + 1
            LDR         r1, 256
            tsx
            lda         $0101,X
            jsr         READ
            bcc         :+
            lda         #0                                  ; (An error, a note: the end)
            tax
:
            sta         rd_n                                ; (The bytes it gave: the rest of the 256 back)
            stx         rd_n + 1
            sec
            lda         ap
            sbc         #<256
            sta         ap
            lda         ap + 1
            sbc         #>256
            sta         ap + 1
            clc
            lda         ap
            adc         rd_n
            sta         ap
            lda         ap + 1
            adc         rd_n + 1
            sta         ap + 1
            clc
            lda         num
            adc         rd_n
            sta         num
            lda         num + 1
            adc         rd_n + 1
            sta         num + 1
            lda         rd_n
            ora         rd_n + 1
            bne         @read
            pla
            jsr         high_close
            PUSHW       num                                 ; (Kept: wait_child's status may use it)
            lda         xt
            jsr         wait_child
            PULLW       num
            MOVR        wa, wa_out
            rts

; ****************************************************************************
; Functions

; The function vr called: its body's text parsed and run, $* the words after its name (xw) meanwhile
call_fn:
            lda         fn_depth
            cmp         #FN_DEPTH_MAX
            bcc         :+
            jmp         deep_error
:
            inc         fn_depth
            ldy         #3                                  ; Its text: p0 (its length, then it)
            lda         (vr),Y
            sta         p0
            iny
            lda         (vr),Y
            sta         p0 + 1
            jsr         var_local_mark
            pha
            PUSHW       p0
            LDR         p1, s_star                          ; $*: the words after the name, for it
            lda         #1
            jsr         var_local_save
            lda         xw
            ldx         xw + 1
            jsr         list_next
            sta         p2
            stx         p2 + 1
            jsr         var_local_set
            PULLW       p0
            ldy         #1
            lda         (p0),Y
            tax
            lda         (p0)
            pha
            clc
            lda         p0
            adc         #2
            sta         p1
            lda         p0 + 1
            adc         #0
            sta         p1 + 1
            pla
            jsr         run_text                            ; (rc.s: .A/.X bytes at p1)
            pla
            jsr         var_local_restore
            dec         fn_depth
            rts

; ****************************************************************************
; Redirections

; The redirection list .A/.X done, in the order they were written (the list has them last first), rc's old fds
; kept (redir_restore puts them back).  OUT: C = 0; or C = 1: one failed (said; $status set)
redir_apply:
            sta         p0
            stx         p0 + 1
            ora         p0 + 1
            bne         :+
            clc
            rts
:
            PUSHW       p0
            ldy         #0                                  ; The ones before it first
            lda         (p0),Y
            tax
            iny
            lda         (p0),Y
            pha
            txa
            plx
            jsr         redir_apply
            PULLW       p0
            bcc         :+
            rts
:
            ldy         #2
            lda         (p0),Y
            sta         t0                                  ; (Its type)
            iny
            lda         (p0),Y
            sta         t1                                  ; (Its fd)
            lda         t0
            cmp         #RD_DUP
            bne         :+
            ldy         #4                                  ; >[n=m]
            lda         (p0),Y
            ldx         t1
            jmp         redir_dup
:
            cmp         #RD_CLOSE
            bne         @file
            lda         t1                                  ; >[n=]
            jsr         save_fd
            lda         t1
            jsr         CLOSE
            clc
            rts

@file:
            lda         t1
            pha
            lda         t0
            pha
            ldy         #5                                  ; Its file: one word
            lda         (p0),Y
            tax
            iny
            lda         (p0),Y
            pha
            txa
            plx
            jsr         expand_one
            sta         xw
            stx         xw + 1
            lda         (xw)
            cmp         #LIST_END
            bne         :+
            jmp         @bad
:
            jsr         list_next_x                         ; (One word only)
            lda         (p0)
            cmp         #LIST_END
            bne         @bad
            ldx         #0                                  ; Its name, into pathbuf
            jsr         name_put
            bcs         @bad
            pla
            sta         t0
            pla
            sta         t1
            LDR         r0, pathbuf
            lda         t0
            cmp         #RD_IN
            bne         :+
            lda         #O_READ
            jsr         OPEN
            bra         @opened
:
            stz         exec_this                           ; (Not in rc's place, rc -c's last: it's rc that closes the
            lda         #O_WRITE                            ;   file, and hears of an error.)  Made if it isn't there
            ldx         t0
            cpx         #RD_OUT
            bne         :+
            ora         #O_TRUNC
:
            jsr         OPEN
            bcc         @append
            cmp         #E_NOENT
            bne         @failed                             ; (C is the compare's now, not OPEN's)
            LDR         r0, pathbuf
            lda         #O_WRITE
            ldx         #0
            jsr         CREATE
            bra         @opened

@append:
            pha                                             ; >>: from its end
            ldx         t0
            cpx         #RD_APPEND
            bne         :+
            stz         r0
            stz         r0 + 1
            stz         r1
            stz         r1 + 1
            ldx         #2
            jsr         SEEK
:
            pla
            clc
@opened:
            bcs         @failed
            cmp         t1                                  ; (Opened as fd t1 itself: t1 was closed, and is
            bne         :+                                  ;   closed again after)
            jsr         save_closed
            clc
            rts
:
            pha                                             ; Fd t1 = it (the old one saved)
            ldx         t1
            jsr         redir_dup
            pla
            jsr         CLOSE
            clc
            rts

@bad:
            pla
            pla
            LDR         r0, s_redir
            jsr         rc_say
            LDR         p1, s_redir
            lda         #15
            jsr         status_word
            sec
            rts

@failed:
            jsr         status_error
            sec
            rts

; p0 = the word after xw's first
list_next_x:
            lda         xw
            ldx         xw + 1
            jsr         list_next
            sta         p0
            stx         p0 + 1
            rts

; Fd .X = fd .A (rc's old fd .X saved first)
redir_dup:
            pha
            txa
            pha
            jsr         save_fd
            pla
            tax
            pla
            jsr         DUP2
            clc
            rts

; Fd .A saved (moved above the children's fds; closed: noted so): for redir_restore
save_fd:
            ldx         fd_save_depth
            cpx         #SAVE_MAX
            bcs         fds_error
            sta         fd_save_fd,X
            pha
            jsr         DUP                                 ; (A copy: kept up high)
            bcc         :+
            pla
            ldx         fd_save_depth
            lda         #$FF
            sta         fd_save_to,X
            inc         fd_save_depth
            rts
:
            jsr         high_fd
            ldx         fd_save_depth
            sta         fd_save_to,X
            inc         fd_save_depth
            pla
            rts

; (No room for another of rc's own fds, or to note one)
fds_error:
            lda         #<s_fds
            ldx         #>s_fds
            jmp         rc_error_ax

; Fd .A noted as closed (a redirection opened it there): for redir_restore, which closes it again
save_closed:
            ldx         fd_save_depth
            cpx         #SAVE_MAX
            bcs         fds_error
            sta         fd_save_fd,X
            lda         #$FF
            sta         fd_save_to,X
            inc         fd_save_depth
            rts

; The redirections back to depth .A: each fd as it was.  What it was meanwhile is closed first: an error of that is
; something written that was lost (a full disk, a card taken out), said once they're all back, and $status set
redir_restore:
            sta         t0
            stz         rr_err
@one:
            lda         fd_save_depth
            cmp         t0
            beq         @done
            bcc         @done
            dec         fd_save_depth
            ldx         fd_save_depth
            lda         fd_save_fd,X
            jsr         CLOSE
            bcc         :+
            cmp         #E_BADF                             ; (>[n=]: it was closed)
            beq         :+
            sta         rr_err
:
            ldx         fd_save_depth
            lda         fd_save_to,X
            cmp         #$FF                                ; (It was closed)
            beq         @one
            pha
            lda         fd_save_fd,X
            tax
            pla
            pha
            jsr         DUP2
            pla
            jsr         high_close
            bra         @one

@done:
            lda         rr_err
            beq         @said
            pha
            LDR         r0, s_rc_colon
            jsr         out2s
            LDR         r0, s_lost
            jsr         out2s
            pla
            jsr         say_error
            LDR         p1, s_lost
            lda         #s_lost_end - s_lost - 1
            jmp         status_word

@said:
            rts

; Every redirection undone (rc_abort's)
redir_restore_all:
            lda         #0
            jmp         redir_restore

; Fd .A moved above the children's fds (RC_FD_HIGH on).  OUT: .A = where it is now
high_fd:
            sta         hf_fd
            ldx         #RC_FD_HIGH
:
            lda         high_used,X
            beq         :+
            inx
            cpx         #FD_MAX
            bne         :-
            jmp         fds_error
:
            inc         high_used,X
            phx
            lda         hf_fd
            jsr         DUP2
            lda         hf_fd
            jsr         CLOSE
            pla
            rts

; The same, for a pipe's end: marked, so that a pipeline cut short can close it (pipe_reap)
high_tmp:
            jsr         high_fd
            tax
            inc         high_used,X
            rts

; rc's high fd .A closed (its slot free)
high_close:
            tax
            stz         high_used,X
            jmp         CLOSE

; ****************************************************************************
; Background tasks: those that have ended, waited for (their records: else the tasks wait for good)
run_bg_reap:
            ldx         #15
@task:
            lda         bg_tasks,X
            cmp         #$FF
            beq         @next
            stx         bg_x
            pha
            LDR         r0, tinfo
            pla
            jsr         TASKINFO
            ldx         bg_x
            lda         tinfo + TI_STATE                    ; (Ended: free, its record waiting)
            bne         @next
            lda         bg_tasks,X
            stz         r0
            stz         r0 + 1
            jsr         WAIT
            ldx         bg_x
            lda         #$FF
            sta         bg_tasks,X
@next:
            dex
            bpl         @task
            rts

; The background tasks waited for: .A = one ($FF: all of them)
wait_bg:
            sta         bg_which
            ldx         #15
@task:
            lda         bg_tasks,X
            cmp         #$FF
            beq         @next
            ldy         bg_which
            cpy         #$FF
            beq         :+
            cmp         bg_which
            bne         @next
:
            stx         bg_x
            jsr         wait_child
            ldx         bg_x
            lda         #$FF
            sta         bg_tasks,X
@next:
            dex
            bpl         @task
            rts

; rc ended: its $status as its exit (code 0 if it's true; else 1, and it as the message)
rc_exits:
            jsr         tell_cwd
            jsr         rc_true
            bcs         :+
            stz         r0
            stz         r0 + 1
            lda         #0
            jmp         EXITS
:
            LDR         p1, s_status
            lda         #6
            jsr         var_get
            jsr         list_flat
            sta         p0
            stx         p0 + 1
            lda         (p0)                                ; (Zero-terminated: in msgbuf, 31 at most)
            cmp         #31
            bcc         :+
            lda         #31
:
            tax
            stz         msgbuf,X
            tay
            beq         :++
:
            lda         (p0),Y
            dey
            sta         msgbuf,Y
            bne         :-
:
            LDR         r0, msgbuf
            lda         #1
            jmp         EXITS

.bss
wa_out:     .res        2
tinfo:      .res        TI_SIZE
ss_a:       .res        1                                   ; (spawn_stage's result, a moment)
ss_p:       .res        1
rd_fd:      .res        1                                   ; (run_capture's read end ...
rd_n:       .res        2                                   ;   and a read's count)
hf_fd:      .res        1
bg_x:       .res        1
bg_which:   .res        1
FN_DEPTH_MAX = 8

.rodata
run_vec:    .word       c_simple, c_brace, c_seq, c_bg, c_and, c_or, c_not, c_pipe, c_if, c_ifnot, c_for
            .word       c_while, c_switch, c_case, c_match, c_fn, c_fndel
s_apid:     .byte       "apid"
s_prog:     .byte       "prog", 0
s_one:      .byte       "1"
empty:      .byte       LIST_END
s_rcpath:   .byte       "#m/rc", 0
s_args:     .byte       "args too long", 0
s_fds:      .byte       "too many fds", 0
s_redir:    .byte       "bad redirection", 0
s_empty:    .byte       "empty argument", 0
s_empty_end:
s_lost:     .byte       "write error", 0
s_lost_end:
