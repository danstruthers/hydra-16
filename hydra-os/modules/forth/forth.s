; ****************************************************************************
; forth - HyForth, rebuilt (docs/design/reimplementation-from-scratch.md, §16): a Forth 2012 system, a program run in place
; from its paged ROM module.  `forth` at rc's prompt starts it; `forth <file` runs a file of source (its lines from
; stdin, as typed ones).  This module is the core: the Core word set, and INCLUDED, INCLUDE, REQUIRED, REQUIRE, \ and
; BYE, to load the rest.  The other word sets are libraries, pre-compiled (forthlib/NAME.s, tools/forthlib.js:
; /lib/forth/NAME.fl), loaded into the dictionary as INCLUDED or REQUIRE names them: Core Extension, Exception, File
; Access, Facility, String, Search-Order and Programming-Tools, with their extensions (but the editor's, the
; assembler's and EKEY's), Double-Number (a few words), and the Hydra's (a sys- word for each system call a program
; makes, made from the specification; SH and RUN, banks and segments, ARGC and ARG).  As it starts, forth INCLUDEs
; /lib/forth/startup.fs, if there is one (the ROM disk's: REQUIRE coreext.fl exception.fl file.fl tools.fl).  Ctrl-C
; (a note) is THROW -28 at the next word, loop or wait.  `forth file.fs [argument ...]` runs a script (the file
; INCLUDED, then the end: code 1 after an error); a file's first line #!... is skipped; a name INCLUDED that isn't
; there, with no / in it, is /lib/forth's (REQUIRE hydra.fs).
;   Subroutine threaded: a word's execution token is its code's address, and a definition is a run of `jsr xt`
; (literals and IF's test compiled inline; a few short words, the return stack's among them, copied in whole: F_INLINE).
; The data stack is the program's zero page, low bytes and high bytes apart (dlo, dhi), indexed by .X, which every
; word keeps as the stack pointer (DS_N: empty; it grows down); the return stack is the 6502's.  The dictionary is the
; task's RAM after the BSS, to DICT_END; the words in ROM have their headers beside their code, chained into the same
; list as the ones loaded or defined in RAM (FORTH's: a word list is a chain of headers).  A header: the link (2: the one before,
; 0 at the first), the name's length and flags (1: F_IMMEDIATE, F_HIDDEN, F_INLINE), the name (as typed: found
; ignoring case), then (F_INLINE) a byte, the code's length (0: called) and F_COMPILE (compile-only: interpreted,
; THROW -14); the code, its xt, follows.  A header's address is its nt.  A colon definition's code is in one of the
; task's RAM banks, its xt a stub that selects it (fcomp.inc's code banks).
;   Input: stdin, a line at a time (the console's cooked lines, or a file's, through rc's <), or a file's (INCLUDED),
; or a string's (EVALUATE): the source before a nested one is kept on the source stack.  Output: fd 1, buffered.  A
; fileid is the system's fd; an ior is 0, or -512 less the system's error code (Gforth's way).  Errors are THROWs
; (Exception), caught in QUIT: the message (with the file and line, from a file), both stacks emptied, the files
; being included closed, and on with the next line.
;   The parts: fcore.inc (stacks, arithmetic, memory), fmath.inc (multiplication and division), ftext.inc (input,
; output, numbers, strings, parsing), fcomp.inc (the compiler: definitions, control flow, defining words), finterp.inc
; (the text interpreter, QUIT, CATCH and THROW, EVALUATE), ffile.inc (files: including them, loading a library),
; fscript.inc (Ctrl-C, scripts), fprog.inc (programs started and waited for: the libraries' SH, RUN and the shell's);
; fdefs.inc has the constants and HEADER, which the libraries use too.  Their words are
; in that order in the dictionary, then the libraries' as they're loaded.  A library calls the core's code by its
; label (obj/gen/forthcore.inc, the build's: the core's labels, as equates; a library is for the core it was built
; with, core_id); the core's code that it uses itself (PICK, AGAIN, CATCH, OPEN-FILE ...), and what compiled
; definitions call (?DO's, VALUE's, DEFER's ...), stays here, headerless, and the library's header jumps to it.

.include "hydra.inc"
.include "hw.inc"
.include "hyx2.inc"
.include "macros.inc"
.include "fdefs.inc"

            HYX2_PROGRAM "forth", main

.zeropage
dlo:        .res        DS_N                                ; The data stack: low bytes ...
dhi:        .res        DS_N                                ;   and high bytes (.X: the top's index)
w:          .res        2                                   ; Scratch pointers ...
w2:         .res        2
w3:         .res        2
tmp:        .res        2                                   ;   and numbers
tmp2:       .res        2
tmp3:       .res        2
xsave:      .res        1                                   ; .X, kept over a system call or a tsx
cnt:        .res        1
here:       .res        2                                   ; The dictionary's next byte
p1:         .res        2                                   ; Pointers (strings, SEE)
p2:         .res        2
lp:         .res        2                                   ; The running definition's locals (locals.fl's): its frame,
                                                            ;   in page 1 (its high byte 1)
fe_ptr:     .res        2                                   ; far_enter's and far_does's: the stub (comp_jsr's: a target)
intr:       .res        1                                   ; $C0: Ctrl-C came (the note handler's), for THROW -28;
                                                            ;   $80: a note for a program's handler (note_pend)
prog_zp:    .res        5                                   ; $7B-$7F: a code word's own (lib asm's); forth never uses them
.assert     prog_zp = $7B, error, "prog_zp: $7B-$7F, the code words' (docs/06-languages/hyforth.md)"

.bss
forth_wl:   .res        4                                   ; FORTH-WORDLIST: a word list is its last header (0: none),
                                                            ;   then the word list made before it (0: none)
wl_last:    .res        2                                   ; The word lists, newest first (a chain: FORTH's last)
current:    .res        2                                   ; The compilation word list
order_n:    .res        1                                   ; The search order: how many word lists ...
order:      .res        ORDER_MAX * 2                       ;   and they (the first searched first)
lastxt:     .res        2                                   ; The definition being made: its xt (RECURSE, DOES>) ...
lasthdr:    .res        2                                   ;   and its header (; shows it)
idx_bank:   .res        1                                   ; The word lists' index (finterp.inc): its bank ($FF:
idx_node:   .res        2                                   ;   none), the node a search is at, and the two word
idx_lastw:  .res        4                                   ;   lists whose records were found last (0: none) and
idx_lastr:  .res        4                                   ;   they; a search's bank and tmp before it
idx_savb:   .res        1
idx_savt:   .res        2
ra_dep:     .res        1                                   ; The read-ahead buffer (ffile.inc's ra_line, in the
ra_fd:      .res        1                                   ;   index's bank): the file's depth (0: none), its fd ...
ra_pos:     .res        4                                   ;   the buffer's place in it ...
ra_len:     .res        2                                   ;   the bytes in it ...
ra_bank:    .res        1                                   ;   and the bank that was selected
heap_lo:    .res        2                                   ; ALLOCATE's heap's start (memory.fl's), to DICT_END: the
                                                            ;   dictionary ends below its page (none: DICT_END)
loc_vec:    .res        2                                   ; The locals library's routine (locals.fl's), for the
                                                            ;   compiler (loc_call); 0: none
blk_vec:    .res        2                                   ; The Block library's (block.fl's): a block source's
                                                            ;   buffer (blk_call); 0: none
num_vec:    .res        2                                   ; The numbers library's routine (numbers.fl's, num_call):
                                                            ;   a word Forth doesn't know that's a number; 0: none
num_custom: .res        1                                   ; <> 0: its base isn't a radix (cells read and shown by it)
num_base:   .res        2                                   ; BASE when its base was last set from it (0: set it again)
num_dov:    .res        2                                   ; Its NVALUE's code (TO knows one by its jsr) and the code
num_to:     .res        2                                   ;   TO compiles for one
num_ovf:    .res        1                                   ; <> 0: >NUMBER's number passed 32 bits (ud_mul_add's)
cmode:      .res        1                                   ; Code banks (fcomp.inc): CM_CODE, CM_DEF ...
dhere:      .res        2                                   ;   the data's HERE while HERE is the code's ...
chere:      .res        2                                   ;   the code's next byte between definitions (0: no bank) ...
cbank:      .res        1                                   ;   its bank ...
cm_bank:    .res        1                                   ;   the bank the program had as the definition began ...
cbanks:     .res        1                                   ;   the banks taken (cbank the last) ...
cbank_tab:  .res        CB_MAX
cb_off:     .res        1                                   ;   <> 0: none (code-banks, hydra.fl's) ...
fe_vec:     .res        2                                   ;   and far_enter's code to call
opt_off:    .res        1                                   ; <> 0: words compiled as they are, not better (fcomp.inc's
                                                            ;   opt_word; optimizing, tools.fl's)
pp_at:      .res        2                                   ; The peephole: HERE just past what can be joined with the
                                                            ;   next word (high byte 0: nothing) ...
pp_start:   .res        2                                   ;   where it begins ...
pp_kind:    .res        1                                   ;   what it is (PK_LIT, or a test: cmp_tpl's) ...
pp_val:     .res        4                                   ;   and a literal's value (and it + 1)
nat_vec:    .res        2                                   ; The native code library's routine (native.fl's, nat_call);
                                                            ;   0: none
loop_i:     .res        2                                   ; The innermost DO's index ...
loop_lim:   .res        2                                   ;   and its limit (fcomp.inc's xdo)
state:      .res        2                                   ; STATE: 0 interpreting, -1 compiling
base:       .res        2                                   ; BASE
src_addr:   .res        2                                   ; The input source (SRC_SIZE bytes, in this order: the
src_len:    .res        2                                   ;   source stack's records are copies): SOURCE ...
to_in:      .res        2                                   ;   >IN ...
src_id:     .res        2                                   ;   SOURCE-ID: 0 stdin, -1 a string, or a fileid ...
src_pos:    .res        4                                   ;   a file's: where the line SOURCE holds starts ...
src_cons:   .res        2                                   ;   the bytes it took (its end too) ...
src_line:   .res        2                                   ;   its number (stdin's too) ...
src_close:  .res        1                                   ;   <> 0: a file, closed at its end ...
src_fdep:   .res        1                                   ;   the files being included (1 ...: this file's) ...
src_blk:    .res        2                                   ;   and BLK: a block's (LOAD's, block.fl's; 0: none)
SRC_SIZE    = * - src_addr
ssp:        .res        1                                   ; The source stack's records (EVALUATE, INCLUDE-FILE)
sstack:     .res        SRC_SIZE * SRC_MAX
handler:    .res        2                                   ; CATCH's frame (the 6502's stack pointer at it), or 0
rsp0:       .res        1                                   ; The 6502's stack pointer as QUIT starts
interactive: .res       1                                   ; <> 0: stdin is the console (prompts)
leaves:     .res        2                                   ; The LEAVEs of the DO being compiled, a chain
hld:        .res        2                                   ; Pictured numeric output: the next char's place
throw_name: .res        2                                   ; The undefined word (its address and length)
throw_nlen: .res        1
abort_msg:  .res        2                                   ; ABORT"'s message (a counted string)
ctlfd:      .res        1                                   ; /dev/consctl's fd: the console in raw mode (KEY, KEY?); $FF: it's not
kq_fd:      .res        1                                   ; KEY?'s (/dev/cons, non-blocking), $FF: not open
sbuf_n:     .res        1                                   ; S" while interpreting: the buffer last used
ilen:       .res        2                                   ; stdin's bytes read ahead: how many ...
ipos:       .res        2                                   ;   and the next
olen:       .res        1                                   ; The output's bytes waiting
err_noted:  .res        1                                   ; <> 0: an error's place noted (THROW's), for QUIT: its
err_line:   .res        2                                   ;   line, and its file (0: stdin; 1 ...: lnames's)
err_fdep:   .res        1
throw_named: .res       1                                   ; <> 0: an OS error is throw_name's (INCLUDED's)
inc_named:  .res        1                                   ; <> 0: INCLUDED has named the file to come
rl_fd:      .res        1                                   ; READ-LINE's: the fd, the bytes read, the line's length
rl_n:       .res        2
rl_file:    .res        1                                   ;   an fd known not to be a pipe (0: none), till another file's opened or a pipe's made
rl_len:     .res        2
cond_lvl:   .res        1                                   ; [IF]'s skipping: how deep, and whether [ELSE] ends it
cond_else:  .res        1
incn_len:   .res        2                                   ; The files INCLUDED (REQUIRED's): their bytes in incn ...
inc_mark:   .res        2                                   ;   and before INCLUDED's last (un-noted if it can't be opened or loaded)
inc_ior:    .res        2                                   ; INCLUDED's: the current directory's error for a bare name (said if /lib/forth has none either)
key_pend:   .res        1                                   ; <> 0: KEY? has a key (key_char) for KEY
key_char:   .res        1
ibuf:       .res        IBUF_SIZE
tib:        .res        TIB_SIZE
obuf:       .res        OBUF_SIZE
holdbuf:    .res        HOLD_SIZE
hold_end:
pad:        .res        PAD_SIZE
wbuf:       .res        WBUF_SIZE
sbuf:       .res        SBUF_SIZE * 2
numacc:     .res        4                                   ; (Numbers: an accumulator, 32 bits ...
numtmp:     .res        4                                   ;   and another)
lbufs:      .res        LINE_BUF * INC_MAX                  ; The files being included: each one's line ...
lnames:     .res        LNAME_SIZE * INC_MAX                ;   and name (counted: INCLUDED's)
incn:       .res        INCN_SIZE                           ; The files INCLUDED: counted names
pathbuf:    .res        PATH_SIZE + 5                       ; A file's name, zero-terminated (for the system; a
                                                            ;   program's, prog_args's, with room before it for /bin/)
statbuf:    .res        SR_SIZE                             ; A stat record
argp:       .res        2                                   ; forth's arguments (main's r0): a script's name first
script:     .res        1                                   ; <> 0: forth file.fs (the file run, then the end)
login:      .res        1                                   ; <> 0: forth -l (newns, then profile.fs)
lastc:      .res        1                                   ; The last character out (emit_a's)
out_hook:   .res        2                                   ; <> 0: what flush gives the output to (the shell's) ...
out_catch:  .res        1                                   ;   and the handler (its low byte) as that began: QUIT's
note_xt:    .res        2                                   ; A program's note handler (on-note's xt), 0: none ...
note_pend:  .res        1                                   ;   and the note waiting for it
argbuf:     .res        ARGS_MAX                            ; A program's arguments (fprog.inc's) ...
prog_map:   .res        5                                   ;   and its fds (SPAWN_FDMAP's: 3, then fds 0-2; or 4)
libs_n:     .res        1                                   ; The libraries loaded, oldest first: how many records ...
libtab:     .res        LR_SIZE * LIB_MAX                   ;   and they (LR_*)
dict:                                                       ; The dictionary, from here (or past forth's arguments: main)

.segment "DATA"
; The note handler, in RAM (either bank may be at $A000 when a note comes): Ctrl-C (NOTE_INTERRUPT) noted in intr
; ($C0), for the next word, loop step or wait to THROW -28, forth going on; another, if a program has a handler for
; it (on-note's: note_xt), noted too (intr $80, note_pend the note), for the next word or loop step to give it to;
; else the default
notes:
            cmp         #NOTE_INTERRUPT
            bne         @other
            lda         #$C0
            sta         intr
            clc
            rts
@other:
            pha
            lda         note_xt + 1
            beq         @default
            pla
            sta         note_pend
            lda         intr
            ora         #$80
            sta         intr
            clc
            rts
@default:
            pla
            sec
            rts

.code
; ****************************************************************************
; The start: the dictionary after the BSS, its end claimed (BREAK), decimal, stdin a console or not, Ctrl-C a
; THROW; the banner (not a script's), and startup.fs (its libraries); then the script, or QUIT
main:
            lda         r0                                  ; Its arguments: a script's name, and its own; or -l
            sta         argp
            lda         r0 + 1
            sta         argp + 1
            stz         script
            stz         login
            ora         r0
            beq         :+
            lda         (r0)
            beq         :+
            inc         script
            cmp         #'-'                                ; (-l: a login shell, no script)
            bne         :+
            ldy         #1
            lda         (r0),y
            cmp         #'l'
            bne         :+
            iny
            lda         (r0),y
            bne         :+
            stz         script
            inc         login
:
            stz         r0                                  ; The dictionary starts at its break: past its BSS, and
            stz         r0 + 1                              ;   past its arguments, if a long list of them is there
            jsr         BREAK
            lda         r0
            sta         here
            lda         r0 + 1
            sta         here + 1
            LDR         r0, DICT_END
            jsr         BREAK
            LDR         r0, notes
            jsr         NOTIFY
            lda         #<DICT_END                          ; No heap, no locals
            sta         heap_lo
            lda         #>DICT_END
            sta         heap_lo + 1
            stz         loc_vec
            stz         loc_vec + 1
            stz         blk_vec
            stz         blk_vec + 1
            jsr         num_none                            ; No numbers library
            stz         cmode                               ; No code bank yet
            stz         chere
            stz         chere + 1
            stz         cbanks
            stz         cb_off
            stz         opt_off
            stz         nat_vec + 1
            lda         #1
            sta         lp + 1
            stz         idx_lastw
            stz         idx_lastw + 1
            stz         idx_lastw + 2
            stz         idx_lastw + 3
            stz         ra_dep
            lda         #$FF                                ; The index's bank: the task's last (all taken, then all
            sta         idx_bank                            ;   but it given back; else one; else none), started
            jsr         BANKS                               ;   at the first search ("ix" not there yet)
            sta         tmp
            cmp         #0
            beq         @nobank
            jsr         BANKS_ALLOC
            bcs         @onebank
            pha                                             ; (The first)
            clc
            adc         tmp
            dec
            sta         idx_bank
            pla
            ldx         tmp
            dex
            beq         @nobank
            jsr         BANKS_FREE
            bra         @nobank
@onebank:
            lda         #1
            jsr         BANKS_ALLOC
            bcs         @nobank
            sta         idx_bank
@nobank:
            ldx         #DS_N
            lda         #<forth_last                        ; FORTH: the ROM's words, and the order and
            sta         forth_wl                            ;   definitions in it alone
            lda         #>forth_last
            sta         forth_wl + 1
            stz         forth_wl + 2
            stz         forth_wl + 3
            lda         #<forth_wl
            sta         wl_last
            sta         current
            ldy         #>forth_wl
            sty         wl_last + 1
            sty         current + 1
            sta         order
            sty         order + 1
            lda         #1
            sta         order_n
            ldy         #SRC_SIZE - 1                       ; The source: stdin (no line yet), none nested
:
            lda         #0
            sta         src_addr,y
            dey
            bpl         :-
            stz         ssp
            stz         err_noted
            stz         throw_named
            stz         inc_named
            stz         incn_len
            stz         incn_len + 1
            stz         libs_n
            lda         #LF
            sta         lastc
            stz         out_hook
            stz         out_hook + 1
            stz         note_xt
            stz         note_xt + 1
            stz         note_pend
            stz         key_pend
            stz         intr
            lda         #10
            sta         base
            stz         base + 1
            stz         handler
            stz         handler + 1
            stz         olen
            stz         ilen
            stz         ilen + 1
            stz         ipos
            stz         ipos + 1
            stz         sbuf_n
            lda         #$FF
            sta         ctlfd
            sta         kq_fd
            stz         interactive                         ; The console on stdin: prompts
            stx         xsave
            LDR         r0, pad                             ; (Its stat record, in pad: unused yet)
            lda         #0
            jsr         FSTAT
            ldx         xsave
            bcs         :+
            lda         pad + SR_DEV
            cmp         #'k'                                ; (The screen's)
            beq         @tty
            cmp         #'c'
            bne         :+
@tty:
            inc         interactive
            lda         script                              ; (The banner: not a script's)
            bne         :+
            jsr         banner
:
            tsx
            stx         rsp0
            ldx         #DS_N
            lda         login                               ; (forth -l: its namespace first, as rc -l's: before it,
            beq         :+                                  ;   there's no /lib to load anything from)
            jsr         do_newns
:
            LDR         w, s_startup
            jsr         startup
            lda         login
            beq         :+
            LDR         w, s_profile
            jsr         startup
:
            lda         script
            beq         :+
            jmp         run_script
:
            jmp         quit

banner:
            LDR         w, s_banner
            jmp         type_z

s_banner:   .byte       "HyForth (Forth 2012), bye to end", LF, 0

; The file w (a counted name), if there is one, INCLUDED: /lib/forth/startup.fs, the libraries forth starts with (the
; ROM's, or a card's or the RAM disk's before it, through the /lib union); or, for forth -l, /lib/forth/profile.fs.
; An error in it: its message, and on
startup:
            lda         (w)
            pha
            clc
            lda         w
            adc         #1
            ldy         w + 1
            bcc         :+
            iny
:
            PUSHAY
            pla
            ldy         #0
            PUSHAY
            lda         #<included
            ldy         #>included
            PUSHAY
            jsr         catch
            lda         dlo,x
            ora         dhi,x
            beq         @done
            lda         dlo,x                               ; (None: nothing said)
            cmp         #<(-512 - E_NOENT)
            bne         @say
            lda         dhi,x
            cmp         #>(-512 - E_NOENT)
            bne         @say
            stz         throw_named
            stz         err_noted
@done:
            inx
            rts
@say:
            jmp         show_error

s_startup:  .byte       S_STARTUP_LEN, "/lib/forth/startup.fs"
S_STARTUP_LEN = * - s_startup - 1
s_profile:  .byte       S_PROFILE_LEN, "/lib/forth/profile.fs"
S_PROFILE_LEN = * - s_profile - 1

; The default namespace (nslib's newns, as init and rc build theirs): forth -l's, and NEWNS's (the Hydra's shell
; library: shell.fl).  Its buffers are the last NS_BSS_SIZE bytes of the index's bank (finterp.inc), selected
; meanwhile, so the dictionary (and ALLOCATE's heap at its top) needn't make room; no bank: THROW -21
do_newns:
            lda         idx_bank
            cmp         #$FF
            bne         :+
            lda         #<-21
            jmp         throw_a
:
            jsr         flush
            lda         RAM_BANK
            pha
            lda         idx_bank
            sta         RAM_BANK
            phx
            jsr         ns_default
            plx
            pla
            sta         RAM_BANK
            rts

; The core's id (tools/forthlib.js: a CRC of its image and the libraries', patched in), which a library must have
core_id:    .word       0

.include "fcore.inc"
.include "fmath.inc"
.include "ftext.inc"
.include "fcomp.inc"
.include "finterp.inc"
.include "ffile.inc"
.include "fscript.inc"
.include "fprog.inc"

forth_last  = .ident(.sprintf("hdr_%d", hdr_n))             ; (The last ROM header: the word list's start)

; nslib (the SDK's: newns), with forth's scratch for its zero page (nothing of forth's runs in it) and the index's
; bank's end for its buffers (do_newns)
NS_ZP       = 1
ns_p        = w
ns_end      = w2
ns_w        = w3
ns_task     = tmp
ns_n        = tmp + 1
ns_fl       = tmp2
ns_fd       = tmp2 + 1
ns_d        = tmp3
ns_len      = tmp3 + 1
ns_line     = p1
NS_BSS      = BANK_WINDOW + $2000 - NS_BSS_SIZE
.include "nslib.s"
