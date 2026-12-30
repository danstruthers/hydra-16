; ****************************************************************************
; kdev - the kernel's own devices (docs/design/reimplementation-from-scratch.md, §14.1), served by a driver of their own
; on srvlib (a boot driver), not by the kernel task: it keeps only tables.  One tree each:
;   #/      the root: an empty directory for each place the base's devices are mounted at (bin dev env proc ram rom sd,
;           and in dev: mod seg), so a listing of / and of /dev shows them; or a system's own list (KDEV_ROOT, below)
;   #n      null (reads as nothing, takes every write), zero (reads as zeros, takes every write), kmesg (the
;           kernel's messages: what it printed on the bring-up console, the boot's too, its last KMESG_SIZE: KMESG;
;           a write adds to them: KLOG)
;   #t      ticks: the tick count (its low 16 bits, TICK_HZ a second), in decimal
;   #m      the modules in the paged ROM, a file each: its image (its header first: SPAWN reads it); bin, the
;           programs alone (bound at /bin)
;   #p      the tasks, a directory each (its number): status (its name, state, parent, CPU time in ticks and note
;           group), ctl (kill, interrupt, note N; stop and start: TASKSTOP; step, next, break and nobreak: TASKSTEP),
;           args, cwd, fd (its open files: TASKREAD's TR_FD), ns, env, regs, mem, ram and note
;   #|      pipes: opening pipe makes a new one (its read end; for O_WRITE, its write end), and R_DUP its other end
;           (PIPE does both); 512 bytes each, 8 of them
;   #e      the environment of the task asking (the kernel keeps it: ENV_GET ...), a file a variable
;   #s      shared segments by name (at /dev/seg): ctl (name NAME N: segment N named, kdev attached to it, so the
;           name keeps it; free NAME), and a file a name, read as its segment's number and banks
;   #r      raw RAM, for init alone (not in the default namespace): task (every task's RAM, task t's at t * $8000,
;           512K) and shared (the shared banks, ID i's at i * $2000, 2M), read only
; A system built on the base may put small devices of its own in this driver, so they don't each take a task: with
; KDEV_X defined (the system's own modules/kdev/kdev.s defines it, and includes this file), kdevxt.inc is its devices'
; letters and trees (SRV_TREES's lines) and kdevx.inc their code, with kx_init (run at the end of init: it may go on,
; SRV_NAP), kx_irq (the irq entry), kx_opened, kx_clunked and kx_stat (srvlib's, for every device here: kx_stat calls
; kd_stat).  HydraOS's are GPIO, I2C and the input controller.
; And a system names the directories of its own root: with KDEV_ROOT defined (in the same kdev.s), kdevroot.inc is #/'s
; tree, tree_root, in place of the one here (SRV_ENTRY lines, a directory each, in their order in a listing; a .word 0),
; then the names it has that aren't below (s_NAME).  HydraOS's kdevroot.inc has 12, and 8 in dev.

.include "hydra.inc"
.include "hw.inc"
.include "hyx2.inc"
.include "macros.inc"
.include "srvlib.inc"

.ifdef KDEV_X
            HYX2_DRIVER "kdev", init, srv_serve, kx_irq, 0, HF_BOOT

SRV_STAT        = kx_stat                                   ; (srvlib: a file's length: kd_stat; and the system's own
SRV_OPENED      = kx_opened                                 ;   devices' hooks, kdevx.inc)
SRV_CLUNKED     = kx_clunked
.else
            HYX2_DRIVER "kdev", init, srv_serve, 0, 0, HF_BOOT

SRV_STAT        = kd_stat                                   ; (srvlib: a file's length)
.endif

PIPE_N          = 8
PIPE_SIZE       = 512
MD_N            = 127                                       ; The module directory's entries, at most (MD_MAX)
NS_N            = 32                                        ; /proc/N/ns: a namespace's entries shown, at most ...
NSBUF_MAX       = 2560                                      ;   and its text's bytes (whole pages): /proc/N/fd's too, a
                                                            ;   directory and FD_MAX lines of a PATH_MAX name each
.assert     <NSBUF_MAX = 0 .and NSBUF_MAX >= PATH_MAX + 1 + FD_MAX * (PATH_MAX + 21), error, "NSBUF_MAX: /proc/N/fd's text"
E_FIDS          = 16                                        ; #e's fids ...
EF_DIR          = 1                                         ;   each the directory ...
EF_VAR          = 2                                         ;   or a variable (0: free)
MBUF            = 512                                       ; /proc/N/mem and ram: a request's bytes at most
EBUF            = 256                                       ; /proc/N/env: a part of the environment read at a time
TI_DRIVER       = $01                                       ; (TASKINFO's flags: a driver)
SG_N            = 16                                        ; #s: names at most (a segment may have several)
SG_NAME         = SRV_DNAME_MAX + 1                         ;   and a name's bytes

.zeropage
pp:         .res        1                                   ; A pipe ...
pend:       .res        1                                   ;   and its end ($80: the write end)
n:          .res        2                                   ; A count
m:          .res        2                                   ; Another
pt:         .res        2                                   ; A pointer
tk:         .res        1                                   ; A task
cnt:        .res        1
want:       .res        1                                   ; A module type wanted (0: any)
sgp:        .res        2                                   ; #s: a name
left:       .res        1
mp:         .res        2                                   ; A module's entry in mdir

.bss
me:         .res        ME_SIZE                             ; A module (MODINFO)
mdir:       .res        MD_N * ME_SIZE                      ; The module directory, kept (it never changes) ...
mlen:       .res        MD_N * 2                            ;   each module's image's length ...
mcount:     .res        1                                   ;   and how many there are
mcur:       .res        1
last_want:  .res        1                                   ; The last module h_list named: of this type ($FF:
last_k:     .res        1                                   ;   none yet), the k-th ...
last_cnt:   .res        1                                   ;   at this entry
chunk:      .res        256                                 ; A page of one (ROMREAD); a task's args or cwd
info:       .res        TI_SIZE                             ; A task (TASKINFO)
nse:        .res        NS_N * NI_SIZE                      ; A task's mount entries (NSINFO's), for its ns ...
nsn:        .res        1                                   ;   how many ...
nsbuf:      .res        NSBUF_MAX                           ;   and its ns, the text
nslen:      .res        2
nsfile:     .res        1                                   ;   which file's it is, ns's or fd's (its entry) ...
nstask:     .res        1                                   ;   and whose
nsseq:      .res        1                                   ; (ns_union's: the last member's place ...
nsfirst:    .res        1                                   ;   0 for the union's first ...
nsi:        .res        1                                   ;   the entries it's looking at ...
nsj:        .res        1
nsbest:     .res        1                                   ;   the next to say ...
nsbseq:     .res        1                                   ;   its place ...
nsm:        .res        1                                   ;   and <> 0 for a mount's line)
rq:         .res        1                                   ; /proc/N/mem's and ram's request (R_READ, R_WRITE) ...
mbuf:       .res        MBUF                                ;   and their bytes
sg_seg:     .res        SG_N                                ; #s: each name's segment ($FF: none) ...
sg_name:    .res        SG_N * SG_NAME                      ;   and the name
ebuf:       .res        EBUF                                ; /proc/N/env: a part of the environment (TASKREAD's TR_ENVAT) ...
eb_at:      .res        2                                   ;   where in it the part starts ...
eb_n:       .res        2                                   ;   the part's bytes ...
eb_pos:     .res        2                                   ;   the next byte wanted ...
eb_used:    .res        2                                   ;   and the environment's bytes in use
kmesg_last: .res        1                                   ; /dev/kmesg: the last byte written
etext:      .res        IO_UNIT                             ; The text's part a read asks for ...
et_want:    .res        2                                   ;   where it starts ...
et_pos:     .res        2                                   ;   the text made so far ...
et_out:     .res        2                                   ;   and its bytes in etext
p_used:     .res        PIPE_N                              ; Each pipe: in use ...
p_rdl:      .res        PIPE_N                              ;   where the next read is ...
p_rdh:      .res        PIPE_N
p_wrl:      .res        PIPE_N                              ;   the next write ...
p_wrh:      .res        PIPE_N
p_cntl:     .res        PIPE_N                              ;   the bytes in it ...
p_cnth:     .res        PIPE_N
p_readers:  .res        PIPE_N                              ;   its ends' fids
p_writers:  .res        PIPE_N
p_buf:      .res        PIPE_N * PIPE_SIZE
ef_kind:    .res        E_FIDS                              ; #e's fids: each its kind (EF_*) ...
ef_task:    .res        E_FIDS                              ;   the task whose environment it's in ...
ef_name:    .res        E_FIDS * (ENV_NAME_MAX + 1)         ;   and a variable's name
ename:      .res        ENV_NAME_MAX + 1                    ; A request's name
secs:       .res        4                                   ; #t's: a time (seconds since 2000-01-01) ...
days:       .res        2                                   ;   its days since then ...
f_year:     .res        2                                   ;   its fields: the year ...
f_mon:      .res        1                                   ;   the month (1-12), date, hour, minute and second (in
f_date:     .res        1                                   ;   this order: fields_text, text_fields)
f_hour:     .res        1
f_min:      .res        1
f_sec:      .res        1
yr:         .res        2                                   ; (The calendar's year at hand)
q:          .res        4                                   ; (div8's and muladd's number ...
mq:         .res        4                                   ;   and muladd's multiplicand)
t:          .res        2
regs:       .res        8                                   ; The time chip's registers (RTC)
rtc_state:  .res        1                                   ; What was found at init (RTC_*)
tbuf:       .res        21                                  ; A time written

.code
; ****************************************************************************
; Init: every device's letter
init:
            ldx         #PIPE_N - 1
:
            stz         p_used,X
            dex
            bpl         :-
            lda         #$FF
            sta         last_want
            stz         kmesg_last
            ldx         #SG_N - 1                           ; (#s: no names)
:
            sta         sg_seg,X
            dex
            bpl         :-
            jsr         md_init
            jsr         time_init                           ; (The clock from the time chip)
            ldx         #0
@letter:
            lda         SRV_TREES,X
            beq         @done
            phx
            jsr         SRV_REGISTER
            plx
            bcs         @failed
            inx
            inx
            inx
            bra         @letter

@done:
.ifdef KDEV_X
            jmp         kx_init                             ; (The system's own devices' init: kdevx.inc)
.else
            clc
.endif
@failed:
            rts

; ****************************************************************************
; #n

h_null:
            cmp         #R_READ
            bne         h_take
            stz         TASK_INBOX + RQ_DONE                ; (Nothing: the end)
            stz         TASK_INBOX + RQ_DONE + 1
            clc
            rts

; A write: all of it taken.  Opens and clunks: nothing to do
h_take:
            cmp         #R_WRITE
            bne         :+
            MOVR        TASK_INBOX + RQ_DONE, TASK_INBOX + RQ_COUNT
:
            clc
            rts

h_zero:
            cmp         #R_READ
            bne         h_take
            MOVR        n, TASK_INBOX + RQ_COUNT            ; Zeros, 64 at a time
            MOVR        r1, TASK_INBOX + RQ_BUF
@part:
            lda         n
            ora         n + 1
            beq         @done
            lda         n + 1
            bne         @full
            lda         n
            cmp         #64
            bcc         :+
@full:
            lda         #64
:
            sta         r2
            stz         r2 + 1
            LDR         r0, zeros
            jsr         CLIENT_WRITE
            sec
            lda         n
            sbc         r2
            sta         n
            bcs         :+
            dec         n + 1
:
            clc
            lda         r1
            adc         r2
            sta         r1
            bcc         @part
            inc         r1 + 1
            bra         @part

@done:
            MOVR        TASK_INBOX + RQ_DONE, TASK_INBOX + RQ_COUNT
            clc
            rts

; ****************************************************************************
; #t: the ticks, and the time

gen_ticks:
            jsr         TICKS
            jsr         srv_tputdec
            lda         #LF
            jsr         srv_tputc
            clc
            rts

; #t's time.  /time reads as the clock (TIME: seconds since 2000-01-01) in the calendar, "2026-10-03 15:04:05"
; and an LF; a write of that text (and an LF, or not) sets the clock (TIME_SET), and the time chip if there's one
; (RTC: an MCP7940N on the I2C bus).  As kdev starts, the clock is set from the chip, if it's kept time (its oscillator
; on, ST, and running, OSCRUN) and holds a date and time (BCD, each field in its range).  /rtc reads as what was found
; then: "running", "stopped" (it's there, but hasn't kept time: set it), or "none".  The chip's year is two digits: a
; time from 2100 on is right till the power goes, then comes back 2000-something.  The calendar is here, in one place:
; seconds to fields and back, for 2000-2135 (a leap year every fourth, but 2100).

RTC_NONE        = 0             ; rtc_state: no time chip ...
RTC_RUNNING     = 1             ;   one that's kept time ...
RTC_STOPPED     = 2             ;   or one that hasn't

; Init's: the clock from the chip, if it's kept time; rtc_state says what was found
time_init:
            stz         rtc_state
            LDR         r0, regs
            lda         #0
            jsr         RTC
            bcs         @done
            lda         #RTC_STOPPED
            sta         rtc_state
            bit         regs                                ; (ST: told to run?)
            bpl         @done
            lda         regs + RTC_WKDAY                    ; (OSCRUN: and does it?)
            and         #RTC_OSCRUN
            beq         @done
            jsr         regs_valid
            bcs         @done
            lda         #RTC_RUNNING
            sta         rtc_state
            jsr         regs_fields
            jsr         fields_secs
            bcs         @done
            MOVR        r0, secs
            MOVR        r1, secs + 2
            jsr         TIME_SET
@done:
            rts

; /time: the clock, as text
gen_time:
            jsr         TIME
            MOVR        secs, r0
            MOVR        secs + 2, r1
            jsr         secs_fields
            jsr         fields_text
            lda         #LF
            jsr         srv_tputc
            clc
            rts

; /time: a read: the clock's text (gen_time), from the offset; a write: "YYYY-MM-DD hh:mm:ss" (and an LF, or not):
; the clock set, and the chip (RTC starts its oscillator, and turns its cell on)
h_time:
            cmp         #R_READ
            bne         :+
            stz         z:srv_tlen
            jsr         gen_time
            jmp         give_text
:
            cmp         #R_WRITE
            beq         :+
            clc
            rts
:
            lda         TASK_INBOX + RQ_COUNT + 1           ; (19 bytes, or 20 with an LF)
            bne         @inval
            lda         TASK_INBOX + RQ_COUNT
            cmp         #19
            bcc         @inval
            cmp         #21
            bcs         @inval
            sta         r2
            stz         r2 + 1
            LDR         r0, tbuf
            MOVR        r1, TASK_INBOX + RQ_BUF
            jsr         CLIENT_READ
            jsr         text_fields
            bcs         @inval
            jsr         fields_secs
            bcs         @inval
            MOVR        r0, secs
            MOVR        r1, secs + 2
            jsr         TIME_SET
            lda         rtc_state                           ; The chip too, if there's one: it runs from now
            beq         :+
            jsr         fields_regs
            LDR         r0, regs
            lda         #1
            jsr         RTC
            bcs         :+                                  ; (It doesn't answer now: the clock's set all the same)
            lda         #RTC_RUNNING
            sta         rtc_state
:
            MOVR        TASK_INBOX + RQ_DONE, TASK_INBOX + RQ_COUNT
            clc
            rts

@inval:
            lda         #E_INVAL
            sec
            rts

; srv_text (srv_tlen bytes) to the client, from the request's offset (past its end: nothing)
give_text:
            stz         TASK_INBOX + RQ_DONE
            stz         TASK_INBOX + RQ_DONE + 1
            lda         TASK_INBOX + RQ_OFFSET + 1
            ora         TASK_INBOX + RQ_OFFSET + 2
            ora         TASK_INBOX + RQ_OFFSET + 3
            bne         @done
            lda         TASK_INBOX + RQ_OFFSET
            cmp         z:srv_tlen
            bcs         @done
            sec                                             ; r2: what's left, or what's asked if less
            lda         z:srv_tlen
            sbc         TASK_INBOX + RQ_OFFSET
            sta         r2
            stz         r2 + 1
            lda         TASK_INBOX + RQ_COUNT + 1
            bne         :+
            lda         TASK_INBOX + RQ_COUNT
            cmp         r2
            bcs         :+
            sta         r2
:
            clc
            lda         #<srv_text
            adc         TASK_INBOX + RQ_OFFSET
            sta         r0
            lda         #>srv_text
            adc         #0
            sta         r0 + 1
            jsr         srv_toclient
@done:
            clc
            rts

; /rtc: what was found as kdev started
gen_rtc:
            ldx         rtc_state
            lda         rtc_lo,X
            pha
            lda         rtc_hi,X
            tax
            pla
            jsr         srv_tputs
            lda         #LF
            jsr         srv_tputc
            clc
            rts

; ****************************************************************************
; The calendar.  The fields: f_year (2, binary), f_mon (1-12), f_date (1-31), f_hour, f_min, f_sec (in that order);
; secs (4): seconds since 2000-01-01; days (2): days since then

; secs -> the fields, and days
secs_fields:
            ldx         #3
:
            lda         secs,X
            sta         q,X
            dex
            bpl         :-
            lda         #60
            jsr         div8
            sta         f_sec
            lda         #60
            jsr         div8
            sta         f_min
            lda         #24
            jsr         div8
            sta         f_hour
            lda         q                                   ; (The days: 16 bits, to 2179)
            sta         days
            lda         q + 1
            sta         days + 1
            lda         #<2000                              ; The year: each one's days off while there are as many
            sta         yr
            lda         #>2000
            sta         yr + 1
@year:
            jsr         year_days                           ; (t)
            lda         q
            cmp         t
            lda         q + 1
            sbc         t + 1
            bcc         @years
            lda         q
            sbc         t                                   ; (C = 1)
            sta         q
            lda         q + 1
            sbc         t + 1
            sta         q + 1
            inc         yr
            bne         @year
            inc         yr + 1
            bra         @year
@years:
            lda         yr
            sta         f_year
            lda         yr + 1
            sta         f_year + 1
            ldx         #1                                  ; The month: each one's days off, the same way
@mon:
            jsr         month_days
            ldy         q + 1
            bne         :+
            cmp         q
            beq         :+
            bcs         @date                               ; (q < its days)
:
            sta         t
            sec
            lda         q
            sbc         t
            sta         q
            lda         q + 1
            sbc         #0
            sta         q + 1
            inx
            bra         @mon
@date:
            stx         f_mon
            lda         q
            inc         a
            sta         f_date
            rts

; The fields -> secs, and days.  OUT: C = 0; or C = 1: not a date the calendar has (the year out of 2000-2135, or
; the date past its month's days)
fields_secs:
            lda         f_year + 1
            cmp         #>2000                              ; (2000-2135: $07D0-$0857)
            bcc         @bad
            bne         :+
            lda         f_year
            cmp         #<2000
            bcc         @bad
:
            lda         f_year + 1
            cmp         #>2136
            bcc         :+
            bne         @bad
            lda         f_year
            cmp         #<2136
            bcs         @bad
:
            lda         f_year                              ; Its date within its month
            sta         yr
            lda         f_year + 1
            sta         yr + 1
            ldx         f_mon
            jsr         month_days
            cmp         f_date
            bcs         @ok
@bad:
            sec
            rts

@ok:
            stz         days                                ; days: the years before it ...
            stz         days + 1
            lda         #<2000
            sta         yr
            lda         #>2000
            sta         yr + 1
@year:
            lda         yr
            cmp         f_year
            bne         :+
            lda         yr + 1
            cmp         f_year + 1
            beq         @months
:
            jsr         year_days
            clc
            lda         days
            adc         t
            sta         days
            lda         days + 1
            adc         t + 1
            sta         days + 1
            inc         yr
            bne         @year
            inc         yr + 1
            bra         @year
@months:
            ldx         #1                                  ;   the months before it ...
@mon:
            cpx         f_mon
            beq         @date
            jsr         month_days
            clc
            adc         days
            sta         days
            bcc         :+
            inc         days + 1
:
            inx
            bra         @mon
@date:
            lda         f_date                              ;   and its days before it
            dec         a
            clc
            adc         days
            sta         days
            sta         q
            lda         days + 1
            adc         #0
            sta         days + 1
            sta         q + 1
            stz         q + 2
            stz         q + 3
            lda         #24                                 ; secs = ((days * 24 + hour) * 60 + minute) * 60 + second
            ldx         f_hour
            jsr         muladd
            lda         #60
            ldx         f_min
            jsr         muladd
            lda         #60
            ldx         f_sec
            jsr         muladd
            ldx         #3
:
            lda         q,X
            sta         secs,X
            dex
            bpl         :-
            clc
            rts

; t = yr's days: 365, or 366 in a leap year
year_days:
            lda         #<365
            sta         t
            lda         #>365
            sta         t + 1
            jsr         is_leap
            bne         :+
            inc         t
:
            rts

; Is yr a leap year (2000-2135: divisible by 4, but 2100)?  OUT: Z = 1 yes.  Keeps .X
is_leap:
            lda         yr
            and         #3
            bne         @no
            lda         yr + 1
            cmp         #>2100
            bne         @yes
            lda         yr
            cmp         #<2100
            beq         @no
@yes:
            lda         #0
            rts

@no:
            lda         #1
            rts

; .A = month .X's days in yr.  Keeps .X
month_days:
            cpx         #2
            beq         :+
            lda         mdays - 1,X
            rts
:
            jsr         is_leap                             ; February: 29 in a leap year
            beq         :+
            lda         #28
            rts
:
            lda         #29
            rts

; q (4 bytes) / .A: the quotient in q, the remainder in .A.  Modifies .X
div8:
            sta         t
            lda         #0
            ldx         #32
@bit:
            asl         q
            rol         q + 1
            rol         q + 2
            rol         q + 3
            rol         a
            bcs         @sub                                ; (Past 255: more than .A)
            cmp         t
            bcc         @next
@sub:
            sbc         t                                   ; (C = 1)
            inc         q
@next:
            dex
            bne         @bit
            rts

; q = q * .A + .X (4 bytes).  Modifies .Y, t, mq
muladd:
            sta         t
            ldy         #3                                  ; mq: q; q: .X
:
            lda         q,Y
            sta         mq,Y
            lda         #0
            sta         q,Y
            dey
            bpl         :-
            stx         q
            ldy         #8                                  ; + mq * .A, a bit at a time
@bit:
            lsr         t
            bcc         @shift
            clc
            ldx         #0
:
            lda         q,X
            adc         mq,X
            sta         q,X
            inx
            txa                                             ; (eor, not cpx: the carry goes on)
            eor         #4
            bne         :-
@shift:
            asl         mq
            rol         mq + 1
            rol         mq + 2
            rol         mq + 3
            dey
            bne         @bit
            rts

; The fields as text (srv_tputc): "2026-10-03 15:04:05"
fields_text:
            lda         f_year
            ldx         f_year + 1
            jsr         srv_tputdec
            ldy         #0                                  ; (.Y: srv_tputc keeps it, not .X)
@field:
            lda         t_sep,Y
            jsr         srv_tputc
            lda         f_mon,Y
            jsr         two
            iny
            cpy         #5
            bne         @field
            rts

; .A (0-99) as two digits.  Keeps .X
two:
            phx
            ldx         #'0' - 1
            sec
:
            inx
            sbc         #10
            bcs         :-
            adc         #10 + '0'
            pha
            txa
            jsr         srv_tputc
            pla
            jsr         srv_tputc
            plx
            rts

; tbuf's text -> the fields: "YYYY-MM-DD hh:mm:ss", each in its range (the month 1-12, the date 1-31, 0-23, 0-59,
; 0-59; the date against its month: fields_secs).  OUT: C = 0; or C = 1: not that
text_fields:
            ldy         #0
            jsr         digits2                             ; The year: two pairs of digits
            bcs         @bad
            sta         q
            jsr         digits2
            bcs         @bad
            tax
            stz         q + 1
            stz         q + 2
            stz         q + 3
            lda         #100
            phy
            jsr         muladd                              ; (q * 100 + the second pair)
            ply
            lda         q
            sta         f_year
            lda         q + 1
            sta         f_year + 1
            ldx         #0                                  ; The rest: a separator, then two digits in range
@field:
            lda         tbuf,Y
            cmp         t_sep,X
            bne         @bad
            iny
            jsr         digits2
            bcs         @bad
            cmp         t_min,X
            bcc         @bad
            cmp         t_max,X
            beq         :+
            bcs         @bad
:
            sta         f_mon,X
            inx
            cpx         #5
            bne         @field
            lda         TASK_INBOX + RQ_COUNT               ; (Then the end, or an LF)
            cmp         #20
            bcc         :+
            lda         tbuf,Y
            cmp         #LF
            bne         @bad
:
            clc
            rts

@bad:
            sec
            rts

; Two digits from tbuf at .Y: .A their value.  OUT: C = 0; or C = 1: not two digits.  .Y past them; keeps .X
digits2:
            lda         tbuf,Y
            sec
            sbc         #'0'
            cmp         #10
            bcs         @bad
            sta         t + 1                               ; (* 10: * 8 + * 2)
            asl
            asl
            adc         t + 1
            asl
            sta         t + 1
            iny
            lda         tbuf,Y
            sec
            sbc         #'0'
            cmp         #10
            bcs         @bad
            clc
            adc         t + 1
            iny
            clc
            rts

@bad:
            sec
            rts

; Do the chip's registers (regs) hold a date and time?  Each field BCD and in its range, 24-hour time, and the bits
; the chip doesn't have 0.  (The date against its month: fields_secs.)  OUT: C = 0 yes; or C = 1
regs_valid:
            ldx         #6
@field:
            lda         regs,X
            and         rtc_unused,X
            bne         @no
            lda         regs,X
            and         rtc_field,X
            cmp         rtc_min,X
            bcc         @no
            cmp         rtc_max,X
            beq         :+
            bcs         @no
:
            and         #$0F                                ; (The low digit: 0-9)
            cmp         #10
            bcs         @no
            dex
            bpl         @field
            clc
            rts

@no:
            sec
            rts

; The chip's registers -> the fields
regs_fields:
            lda         regs + 6                            ; The year: 2000 on
            jsr         unbcd
            clc
            adc         #<2000
            sta         f_year
            lda         #0
            adc         #>2000
            sta         f_year + 1
            ldx         #4                                  ; The rest, from their registers
@field:
            ldy         rtc_reg,X
            lda         regs,Y
            and         rtc_field,Y
            jsr         unbcd
            sta         f_mon,X
            dex
            bpl         @field
            rts

; The fields (and days) -> the chip's registers: the day of the week 1-7 from Sunday (2000-01-01 was a Saturday, 7).
; The control is as it was read (time_init's); ST and VBATEN are RTC's
fields_regs:
            ldx         #4
@field:
            lda         f_mon,X
            jsr         bcd
            ldy         rtc_reg,X
            sta         regs,Y
            dex
            bpl         @field
            lda         f_year                              ; The year: f_year / 100's remainder
            sta         q
            lda         f_year + 1
            sta         q + 1
            stz         q + 2
            stz         q + 3
            lda         #100
            jsr         div8
            jsr         bcd
            sta         regs + 6
            lda         days                                ; The day of the week: (days + 6) mod 7 + 1
            sta         q
            lda         days + 1
            sta         q + 1
            stz         q + 2
            stz         q + 3
            lda         #7
            jsr         div8
            clc
            adc         #6
            cmp         #7
            bcc         :+
            sbc         #7
:
            inc         a
            sta         regs + RTC_WKDAY
            rts

; .A (0-99) in BCD.  Keeps .X
bcd:
            phx
            ldx         #$FF
            sec
:
            inx
            sbc         #10
            bcs         :-
            adc         #10
            sta         t
            txa
            asl
            asl
            asl
            asl
            ora         t
            plx
            rts

; .A (BCD) in binary
unbcd:
            pha
            lsr
            lsr
            lsr
            lsr
            sta         t                                   ; (Tens: * 10 = * 8 + * 2)
            asl
            asl
            adc         t
            asl
            sta         t
            pla
            and         #$0F
            clc
            adc         t
            rts

.rodata
mdays:      .byte       31, 0, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31  ; (February: month_days')
t_sep:      .byte       "-- ::"                             ; Before the month, date, hour, minute, second
t_min:      .byte       1, 1, 0, 0, 0
t_max:      .byte       12, 31, 23, 59, 59
rtc_reg:    .byte       5, 4, 2, 1, 0                       ; The month's, date's, hour's, minute's, second's register
;                         sec  min  hour day  date mon  year
rtc_field:  .byte       $7F, $7F, $3F, $07, $3F, $1F, $FF
rtc_unused: .byte       $00, $80, $C0, $C0, $C0, $C0, $00   ; (The hour: 12-hour time's bit too, never set)
rtc_min:    .byte       $00, $00, $00, $01, $01, $01, $00
rtc_max:    .byte       $59, $59, $23, $07, $31, $12, $99
rtc_lo:     .lobytes    s_none, s_running, s_stopped
rtc_hi:     .hibytes    s_none, s_running, s_stopped
s_none:     .byte       "none", 0
s_running:  .byte       "running", 0
s_stopped:  .byte       "stopped", 0

.code

; ****************************************************************************
; #m: the modules, a file each (its id: its entry in the module directory), read as its image in the paged ROM, its
; header first (SPAWN reads it so: a module runs in place); #m/bin, the programs alone (bind -a '#m/bin' /bin)

h_bins:
            ldy         #HT_PROGRAM                         ; (#m/bin: the programs)
            bra         h_list

h_mods:
            ldy         #0                                  ; (#m: every module)
h_list:
            sty         want
            cmp         #DYN_FIND
            beq         @find
            cmp         #DYN_IDNAME
            beq         @idname
            lda         z:srv_k                             ; DYN_NAME: the srv_k-th of those wanted
            sta         left
            stz         cnt
            lda         want                                ; (The one after the last named: on from it, not
            cmp         last_want                           ;   from the start again, as a directory is read)
            bne         @name
            lda         last_k
            inc         a
            cmp         z:srv_k
            bne         @name
            ldx         last_cnt
            inx
            stx         cnt
            stz         left
@name:
            jsr         mod_next
            bcs         @done
            lda         left
            beq         @named
            dec         left
            inc         cnt
            bra         @name

@named:
            lda         want
            sta         last_want
            lda         z:srv_k
            sta         last_k
            lda         cnt
            sta         last_cnt
@this:
            lda         cnt
            clc
@done:
            rts

@idname:
            txa
            jmp         mod_name

@find:                                                      ; The one named at srv_p: the directory's names
            sec                                             ;   compared where they are, the one found alone
            lda         z:srv_p                             ;   copied (mod_name: a copy of each made SPAWN of
            sbc         #ME_NAME                            ;   #m/NAME grow with every module before it).  (r3:
            sta         r3                                  ;   srv_p less ME_NAME, so .Y walks both)
            lda         z:srv_p + 1
            sbc         #0
            sta         r3 + 1
            stz         cnt
@try:
            lda         cnt
            cmp         mcount
            bcs         @noent
            jsr         md_at
            lda         want                                ; (A type wanted: the others passed over)
            beq         :+
            ldy         #ME_TYPE
            cmp         (mp),Y
            bne         @skip
:
            ldy         #ME_NAME                            ; Its name (12 bytes at most, zero-padded) ...
@char:
            lda         (mp),Y
            beq         @end
            cmp         (r3),Y
            bne         @skip
            iny
            cpy         #ME_NAME + 12
            bne         @char
@end:
            lda         (r3),Y                              ;   and srv_p's ends there too (as srv_same's)
            beq         @found
            cmp         #'/'
            beq         @found
            cmp         #' '
            beq         @found
            cmp         #LF
            beq         @found
@skip:
            inc         cnt
            bra         @try

@found:
            lda         cnt
            jsr         mod_name
            bra         @this

@noent:
            lda         #E_NOENT
            sec
            rts

; The first module wanted (want: a type, or 0 for any) from entry cnt on: cnt = it, its entry in me, its name in
; srv_dname.  OUT: C = 0; or C = 1: no more
mod_next:
            lda         cnt
            jsr         mod_name
            bcs         @done
            lda         want
            beq         @done                               ; (C = 0)
            cmp         me + ME_TYPE
            clc
            beq         @done
            inc         cnt
            bra         mod_next

@done:
            rts

; The module directory, kept: each entry (MODINFO's) and its image's length (from its header: its last bank's,
; after 16K for each bank before it).  At init: the directory never changes, and looking a module up through the
; kernel each time (a KCALL an entry) made SPAWN and ls /bin grow with every module in the ROM
md_init:
            stz         mcount
@entry:
            lda         mcount
            cmp         #MD_N
            bcs         @done
            jsr         md_at
            MOVR        r0, mp
            lda         mcount
            jsr         MODINFO
            bcs         @done
            lda         #<(PROM_WINDOW + HX_LENGTH)         ; Its length (its header at its page: ME_PAGE)
            sta         r0
            ldy         #ME_PAGE
            lda         (mp),Y
            clc
            adc         #>PROM_WINDOW
            sta         r0 + 1
            LDR         r1, n
            LDR         r2, 2
            ldy         #ME_BANK
            lda         (mp),Y
            jsr         ROMREAD
            bcc         :+
            stz         n
            stz         n + 1
:
            ldy         #ME_BANKS
            lda         (mp),Y
            dec         a
            cmp         #4                                  ; (Past four banks, 64K: a file's most, its first 64K)
            bcc         :+
            lda         #$FF
            sta         n
            sta         n + 1
            bra         @len
:
            .repeat     6                                   ; (Banks before the last: 64 pages each)
            asl
            .endrepeat
            clc
            adc         n + 1
            sta         n + 1
@len:
            lda         mcount
            asl
            tax
            lda         n
            sta         mlen,X
            lda         n + 1
            sta         mlen + 1,X
            inc         mcount
            bra         @entry

@done:
            rts

; mp = module .A's entry in mdir
md_at:
            stz         mp + 1
            .repeat     4
            asl
            rol         mp + 1
            .endrepeat
            clc
            adc         #<mdir
            sta         mp
            lda         mp + 1
            adc         #>mdir
            sta         mp + 1
            rts

; Module .A: its entry in me, its name in srv_dname.  OUT: C = 0; or C = 1, .A = E_NOENT (no such module)
mod_name:
            cmp         mcount
            bcs         @none
            jsr         md_at
            ldy         #ME_SIZE - 1
:
            lda         (mp),Y
            sta         me,Y
            dey
            bpl         :-
            ldx         #0
:
            lda         me + ME_NAME,X
            sta         srv_dname,X
            beq         :+
            inx
            cpx         #12
            bne         :-
            stz         srv_dname,X
:
            clc
            rts

@none:
            lda         #E_NOENT
            sec
            rts

; Module .A: its entry in me, and its image's length in n.  OUT: C = 0; or C = 1, .A = E_NOENT (no such module)
mod_length:
            sta         mcur
            jsr         mod_name
            bcs         @done
            lda         mcur
            asl
            tax
            lda         mlen,X
            sta         n
            lda         mlen + 1,X
            sta         n + 1
            clc
@done:
            rts

; A module's file: from the read's offset, a page of the paged ROM at a time (through chunk: ROMREAD) to the client.
; Opens and clunks: nothing to do
h_image:
            cmp         #R_READ
            beq         :+
            clc
            rts
:
            lda         srv_fid_aux,X
            jsr         mod_length                          ; n: its length
            bcs         @done
            jsr         img_left                            ; m: what to send
            MOVR        pt, TASK_INBOX + RQ_OFFSET          ; pt: where in the image
@part:
            lda         m
            ora         m + 1
            beq         @end
            jsr         img_part
            bcc         @part
            rts

@end:
            clc
@done:
            rts

; m = what's left of the image (n bytes) after the read's offset (none past its end), or what the read asks for if
; less; RQ_DONE = 0
img_left:
            stz         TASK_INBOX + RQ_DONE
            stz         TASK_INBOX + RQ_DONE + 1
            stz         m
            stz         m + 1
            lda         TASK_INBOX + RQ_OFFSET + 2
            ora         TASK_INBOX + RQ_OFFSET + 3
            bne         @done
            sec
            lda         n
            sbc         TASK_INBOX + RQ_OFFSET
            tax
            lda         n + 1
            sbc         TASK_INBOX + RQ_OFFSET + 1
            bcc         @done
            stx         m
            sta         m + 1
            lda         TASK_INBOX + RQ_COUNT
            cmp         m
            lda         TASK_INBOX + RQ_COUNT + 1
            sbc         m + 1
            bcs         @done
            MOVR        m, TASK_INBOX + RQ_COUNT
@done:
            rts

; The next part, to pt's page's end (or m bytes, if less), from the paged ROM to the client, after what's sent;
; pt, m and RQ_DONE moved on.  OUT: C = 0; or C = 1, .A = ROMREAD's error
img_part:
            lda         #0                                  ; r2: to the page's end (256 - pt's low byte) ...
            sec
            sbc         pt
            sta         r2
            lda         #1
            sbc         #0
            sta         r2 + 1
            lda         m                                   ;   or what's left, if less
            cmp         r2
            lda         m + 1
            sbc         r2 + 1
            bcs         :+
            MOVR        r2, m
:
            lda         pt                                  ; r0: where in its bank (pt's bank: pt / 16K after
            sta         r0                                  ;   its first)
            lda         pt + 1
            and         #$3F
            clc
            adc         #>PROM_WINDOW
            adc         me + ME_PAGE                        ; (A module packed with others: from its page; one
            sta         r0 + 1                              ;   bank, so pt is in it)
            LDR         r1, chunk
            lda         pt + 1
            rol
            rol
            rol
            and         #3
            clc
            adc         me + ME_BANK
            jsr         ROMREAD
            bcs         @done
            LDR         r0, chunk                           ; To the client: its buffer, after what's sent
            clc
            lda         TASK_INBOX + RQ_BUF
            adc         TASK_INBOX + RQ_DONE
            sta         r1
            lda         TASK_INBOX + RQ_BUF + 1
            adc         TASK_INBOX + RQ_DONE + 1
            sta         r1 + 1
            jsr         CLIENT_WRITE
            clc
            lda         TASK_INBOX + RQ_DONE
            adc         r2
            sta         TASK_INBOX + RQ_DONE
            lda         TASK_INBOX + RQ_DONE + 1
            adc         r2 + 1
            sta         TASK_INBOX + RQ_DONE + 1
            clc
            lda         pt
            adc         r2
            sta         pt
            lda         pt + 1
            adc         r2 + 1
            sta         pt + 1
            sec
            lda         m
            sbc         r2
            sta         m
            lda         m + 1
            sbc         r2 + 1
            sta         m + 1
            clc
@done:
            rts

; srvlib's SRV_STAT: the lengths of kdev's files that have one: a module's file's, its image's; /time's, 20; /proc/N/mem's
; and ram's; and a pipe's
kd_stat:
            jsr         mod_stat
            ; (On to a pipe's)

; An open pipe's length, at either end: the bytes in it, not read yet (as Plan 9's).  By name (a directory's listing)
; it's 0: no pipe
pipe_stat:
            lda         TASK_INBOX + RQ_TYPE
            cmp         #R_STAT
            bne         @done
            ldy         #SE_HANDLER
            lda         (srv_ent),Y
            cmp         #<h_pipe
            bne         @done
            iny
            lda         (srv_ent),Y
            cmp         #>h_pipe
            bne         @done
            ldx         srv_fid
            lda         srv_fid_aux,X
            and         #$7F
            tay
            lda         p_cntl,Y
            sta         srv_stat + SR_LENGTH
            lda         p_cnth,Y
            sta         srv_stat + SR_LENGTH + 1
@done:
            rts

mod_stat:
            ldy         #SE_HANDLER                         ; (/time: h_time's)
            lda         (srv_ent),Y
            cmp         #<h_time
            bne         :+
            iny
            lda         (srv_ent),Y
            cmp         #>h_time
            bne         :+
            lda         #20
            sta         srv_stat + SR_LENGTH
            rts
:
            ldy         #SE_HANDLER                         ; (/proc/N/mem: 64K)
            lda         (srv_ent),Y
            cmp         #<h_mem
            bne         :+
            iny
            lda         (srv_ent),Y
            cmp         #>h_mem
            bne         :+
            lda         #1
            sta         srv_stat + SR_LENGTH + 2
            rts
:
            ldy         #SE_HANDLER                         ; (/proc/N/ram: to the last good module's banks'
            lda         (srv_ent),Y                         ;   end: 128K a module)
            cmp         #<h_ram
            bne         :+
            iny
            lda         (srv_ent),Y
            cmp         #>h_ram
            bne         :+
            jsr         BANKS
            ldx         #16
@last:
            dex
            bmi         @none
            jsr         mod_bit
            beq         @last
            inx                                             ; (Modules to it: * $20000)
            txa
            asl
            sta         srv_stat + SR_LENGTH + 2
@none:
            rts
:
            ldy         #SE_HANDLER                         ; (A module's file: h_image's)
            lda         (srv_ent),Y
            cmp         #<h_image
            bne         @done
            iny
            lda         (srv_ent),Y
            cmp         #>h_image
            bne         @done
            lda         z:srv_id                            ; (Its length kept: mlen.  Not mod_length's copy of its
            cmp         mcount                              ;   entry: ls /bin stats every program)
            bcs         @done
            asl
            tax
            lda         mlen,X
            sta         srv_stat + SR_LENGTH
            lda         mlen + 1,X
            sta         srv_stat + SR_LENGTH + 1
@done:
            rts

; ****************************************************************************
; #e: the environment of the task asking (the kernel's: ENV_GET, ENV_PUT, ENV_DEL, ENV_NAME), a file a variable.  A
; raw device (SK_RAW: its fids its own, E_FIDS of them): a fid is the directory, or a variable (its name, and the
; task whose it is: the opener's, so a child given the fd reads its parent's).  Opening one with O_TRUNC, or
; creating one, empties it (or makes it); a write sets the value from its offset to its end (rc writes a variable
; whole, from 0); a read past the end is the end.  The directory reads as a stat record a variable, in the order
; they were made.

h_env:
            ldx         #E_NREQ - 1
:
            cmp         e_reqs,X
            beq         :+
            dex
            bpl         :-
            lda         #E_NOSYS
            sec
            rts
:
            txa
            asl
            tax
            jmp         (e_reqvec,X)

; R_OPEN: the directory (for reading), or a variable there is
e_open:
            jsr         e_path
            bcs         e_done
            beq         @dir
            jsr         e_length                            ; (There?)
            bcs         e_done
            lda         TASK_INBOX + RQ_MODE
            and         #O_TRUNC
            beq         :+
            jsr         e_empty
            bcs         e_done
:
            lda         #EF_VAR
            jmp         e_newfid

@dir:
            lda         TASK_INBOX + RQ_MODE
            and         #O_RW_MASK | O_TRUNC
            beq         :+
            lda         #E_ISDIR
            sec
            rts
:
            lda         #EF_DIR
            jmp         e_newfid

; R_CREATE: a variable, empty (made, or emptied)
e_create:
            jsr         e_path
            bcs         e_done
            beq         @perm
            lda         TASK_INBOX + RQ_PERM                ; (No directories)
            and         #DM_DIR
            bne         @perm
            jsr         e_empty
            bcs         e_done
            lda         #EF_VAR
            jmp         e_newfid

@perm:
            lda         #E_PERM
            sec
e_done:
            rts

; R_REMOVE: a variable
e_remove:
            jsr         e_path
            bcs         e_done
            beq         @perm
            LDR         r0, ename
            lda         TASK_INBOX + RQ_CLIENT
            jmp         ENV_DEL

@perm:
            lda         #E_PERM
            sec
            rts

; R_CLUNK
e_clunk:
            jsr         e_fid
            bcs         e_done
            stz         ef_kind,X
e_ok:
            clc
            rts

; R_DUP: another fid as the request's
e_dup:
            jsr         e_fid
            bcs         e_done
            stx         cnt
            jsr         e_slot                              ; (.X: a free one)
            bcs         e_done
            ldy         cnt
            lda         ef_kind,Y
            sta         ef_kind,X
            lda         ef_task,Y
            sta         ef_task,X
            lda         cnt                                 ; Its name: the old one's
            jsr         e_namep
            MOVR        pt, r0
            txa
            jsr         e_namep
            ldy         #ENV_NAME_MAX
:
            lda         (pt),Y
            sta         (r0),Y
            dey
            bpl         :-
            jmp         e_answer

; R_STAT: the directory's record, or the variable's
e_stat:
            jsr         e_fid
            bcs         e_done
            jsr         e_record
            bcs         e_done
            LDR         r0, srv_stat
            MOVR        r1, TASK_INBOX + RQ_BUF
            LDR         r2, SR_SIZE
            MOVR        TASK_INBOX + RQ_DONE, r2
            jsr         CLIENT_WRITE
            clc
            rts

; R_READ: the directory's records, or the value from the offset (256 bytes at a time, through chunk)
e_read:
            jsr         e_fid
            bcs         @done
            stz         TASK_INBOX + RQ_DONE
            stz         TASK_INBOX + RQ_DONE + 1
            lda         ef_kind,X
            cmp         #EF_DIR
            bne         @value
            jmp         e_readdir

@value:
            lda         TASK_INBOX + RQ_OFFSET + 2          ; (Past 64K: past the end)
            ora         TASK_INBOX + RQ_OFFSET + 3
            bne         @end
@part:
            jsr         e_part                              ; n: what's left of the count, 256 at most
            beq         @end
            ldx         TASK_INBOX + RQ_FID
            jsr         e_at                                ; r0: the name; r3: the offset + what's done
            LDR         r1, chunk
            MOVR        r2, n
            lda         ef_task,X
            jsr         ENV_GET
            bcs         @done
            sta         m                                   ; n: what came (the value's rest, n at most)
            stx         m + 1
            lda         m
            cmp         n
            lda         m + 1
            sbc         n + 1
            bcs         :+
            MOVR        n, m
:
            lda         n
            ora         n + 1
            beq         @end
            LDR         r0, chunk                           ; To the client, after what's sent
            jsr         e_client
            MOVR        r2, n
            jsr         CLIENT_WRITE
            jsr         e_moved
            lda         n + 1                               ; (A whole 256: there may be more)
            bne         @part
@end:
            clc
@done:
            rts

; R_WRITE: the value from the offset, 256 bytes at a time (through chunk)
e_write:
            jsr         e_fid
            bcs         @done
            stz         TASK_INBOX + RQ_DONE
            stz         TASK_INBOX + RQ_DONE + 1
            lda         ef_kind,X
            cmp         #EF_DIR
            beq         @isdir
            lda         TASK_INBOX + RQ_OFFSET + 2          ; (Past 64K: no room)
            ora         TASK_INBOX + RQ_OFFSET + 3
            bne         @nomem
@part:
            jsr         e_part
            beq         @end
            LDR         r0, chunk                           ; From the client ...
            jsr         e_client
            MOVR        r2, n
            jsr         CLIENT_READ
            ldx         TASK_INBOX + RQ_FID                 ; ... into the value
            jsr         e_at
            LDR         r1, chunk
            MOVR        r2, n
            lda         ef_task,X
            jsr         ENV_PUT
            bcs         @done
            jsr         e_moved
            bra         @part

@end:
            clc
@done:
            rts

@isdir:
            lda         #E_ISDIR
            sec
            rts

@nomem:
            lda         #E_NOMEM
            sec
            rts

; The directory's records from the offset (a record's start), as many as the count holds: a variable each
e_readdir:
            lda         TASK_INBOX + RQ_OFFSET              ; (A record's start)
            and         #SR_SIZE - 1
            bne         @inval
            lda         TASK_INBOX + RQ_OFFSET + 2
            ora         TASK_INBOX + RQ_OFFSET + 3
            bne         @end
            lda         TASK_INBOX + RQ_OFFSET + 1          ; cnt: the first record's number (offset / 64)
            sta         cnt
            lda         TASK_INBOX + RQ_OFFSET
            asl
            rol         cnt
            asl
            rol         cnt
@record:
            sec                                             ; Room for another?
            lda         TASK_INBOX + RQ_COUNT
            sbc         TASK_INBOX + RQ_DONE
            tay
            lda         TASK_INBOX + RQ_COUNT + 1
            sbc         TASK_INBOX + RQ_DONE + 1
            bne         :+
            cpy         #SR_SIZE
            bcc         @end
:
            LDR         r0, ename
            ldx         TASK_INBOX + RQ_FID
            lda         ef_task,X
            ldx         cnt
            jsr         ENV_NAME                            ; (Past the last: the end)
            bcs         @end
            jsr         e_varrec
            LDR         r0, srv_stat
            jsr         e_client
            LDR         r2, SR_SIZE
            jsr         CLIENT_WRITE
            clc
            lda         TASK_INBOX + RQ_DONE
            adc         #SR_SIZE
            sta         TASK_INBOX + RQ_DONE
            bcc         :+
            inc         TASK_INBOX + RQ_DONE + 1
:
            inc         cnt
            bra         @record

@end:
            clc
            rts

@inval:
            lda         #E_INVAL
            sec
            rts

; ---- #e's pieces

; The request's name (TASK_PATH, past its slashes) into ename.  OUT: C = 0, Z = 1: none (the directory); Z = 0: a
; variable's; or C = 1, .A = E_NOENT (a name in a variable), E_NAMETOOLONG
e_path:
            ldx         #0
:
            lda         TASK_PATH,X
            cmp         #'/'
            bne         :+
            inx
            bra         :-
:
            ldy         #0
@char:
            lda         TASK_PATH,X
            sta         ename,Y
            beq         @end
            cmp         #'/'
            beq         @noent
            inx
            iny
            cpy         #ENV_NAME_MAX + 1
            bne         @char
            lda         #E_NAMETOOLONG
            sec
            rts

@end:
            cpy         #0                                  ; (Z: none)
            clc
            rts

@noent:
            lda         #E_NOENT
            sec
            rts

; The client's variable ename: its length in n.  OUT: C = 0; or C = 1, .A = E_NOENT
e_length:
            LDR         r0, ename
            stz         r2
            stz         r2 + 1
            stz         r3
            stz         r3 + 1
            lda         TASK_INBOX + RQ_CLIENT
            jsr         ENV_GET
            sta         n
            stx         n + 1
            rts

; The client's variable ename, empty (made, if it isn't there).  OUT: C = 0; or C = 1, .A = ENV_PUT's error
e_empty:
            LDR         r0, ename
            stz         r2
            stz         r2 + 1
            stz         r3
            stz         r3 + 1
            lda         TASK_INBOX + RQ_CLIENT
            jmp         ENV_PUT

; A fid made, of kind .A, for the client and ename; the answer: RQ_FID, RQ_PERM.  OUT: C = 0; or C = 1, .A = E_NFILE
e_newfid:
            pha
            jsr         e_slot
            pla
            bcc         :+
            rts
:
            sta         ef_kind,X
            lda         TASK_INBOX + RQ_CLIENT
            sta         ef_task,X
            txa
            jsr         e_namep
            ldy         #ENV_NAME_MAX
:
            lda         ename,Y
            sta         (r0),Y
            dey
            bpl         :-
e_answer:                                                   ; (Fid .X: the answer)
            stx         TASK_INBOX + RQ_FID
            lda         ef_kind,X
            cmp         #EF_DIR
            lda         #QT_FILE
            bcc         :+
            lda         #QT_DIR
:
            sta         TASK_INBOX + RQ_PERM
            clc
            rts

; A free fid.  OUT: C = 0, .X = it; or C = 1, .A = E_NFILE
e_slot:
            ldx         #E_FIDS - 1
:
            lda         ef_kind,X
            beq         @got
            dex
            bpl         :-
            lda         #E_NFILE
            sec
            rts

@got:
            clc
            rts

; The request's fid: .X.  OUT: C = 0; or C = 1, .A = E_BADF
e_fid:
            ldx         TASK_INBOX + RQ_FID
            cpx         #E_FIDS
            bcs         @badf
            lda         ef_kind,X
            beq         @badf
            clc
            rts

@badf:
            lda         #E_BADF
            sec
            rts

; r0 = fid .A's name (ef_name + .A * 32).  Keeps .X
e_namep:
            stz         r0 + 1
            .repeat     5
            asl
            rol         r0 + 1
            .endrepeat
            clc
            adc         #<ef_name
            sta         r0
            lda         r0 + 1
            adc         #>ef_name
            sta         r0 + 1
            rts

.assert     ENV_NAME_MAX + 1 = 32, error, "e_namep: a fid's name is 32 bytes"

; r0 = fid .X's name; r3 = the request's offset + what's done.  Keeps .X
e_at:
            txa
            jsr         e_namep
            clc
            lda         TASK_INBOX + RQ_OFFSET
            adc         TASK_INBOX + RQ_DONE
            sta         r3
            lda         TASK_INBOX + RQ_OFFSET + 1
            adc         TASK_INBOX + RQ_DONE + 1
            sta         r3 + 1
            rts

; n = what's left of the request's count (256 at most).  OUT: Z = 1: none
e_part:
            sec
            lda         TASK_INBOX + RQ_COUNT
            sbc         TASK_INBOX + RQ_DONE
            sta         n
            lda         TASK_INBOX + RQ_COUNT + 1
            sbc         TASK_INBOX + RQ_DONE + 1
            sta         n + 1
            beq         :+
            lda         #1                                  ; (256)
            sta         n + 1
            stz         n
:
            lda         n
            ora         n + 1
            rts

; r1 = the client's buffer, after what's done
e_client:
            clc
            lda         TASK_INBOX + RQ_BUF
            adc         TASK_INBOX + RQ_DONE
            sta         r1
            lda         TASK_INBOX + RQ_BUF + 1
            adc         TASK_INBOX + RQ_DONE + 1
            sta         r1 + 1
            rts

; RQ_DONE += n
e_moved:
            clc
            lda         TASK_INBOX + RQ_DONE
            adc         n
            sta         TASK_INBOX + RQ_DONE
            lda         TASK_INBOX + RQ_DONE + 1
            adc         n + 1
            sta         TASK_INBOX + RQ_DONE + 1
            rts

; srv_stat: fid .X's record (the directory's, or its variable's: its length now).  OUT: C = 0; or C = 1, .A = ENV_GET's
; error (the variable gone)
e_record:
            lda         ef_kind,X
            cmp         #EF_DIR
            beq         @dir
            phx
            txa
            jsr         e_namep
            ldy         #ENV_NAME_MAX                       ; Its name, into ename
:
            lda         (r0),Y
            sta         ename,Y
            dey
            bpl         :-
            plx
            LDR         r0, ename
            stz         r2
            stz         r2 + 1
            stz         r3
            stz         r3 + 1
            lda         ef_task,X
            jsr         ENV_GET
            bcc         e_varrec                            ; (.A/.X: its length)
            rts

@dir:
            jsr         e_blank
            lda         #'/'
            sta         srv_stat + SR_NAME
            lda         #QT_DIR
            sta         srv_stat + SR_QTYPE
            lda         #$6D                                ; (r-x for all, a directory)
            sta         srv_stat + SR_MODE
            lda         #$01 | DM_DIR
            sta         srv_stat + SR_MODE + 1
            clc
            rts

; srv_stat: a variable's record (ename, .A/.X its length).  OUT: C = 0
e_varrec:
            pha
            phx
            jsr         e_blank
            ldx         #ENV_NAME_MAX
:
            lda         ename,X
            sta         srv_stat + SR_NAME,X
            dex
            bpl         :-
            lda         #$B6                                ; (rw for all)
            sta         srv_stat + SR_MODE
            lda         #$01
            sta         srv_stat + SR_MODE + 1
            pla
            sta         srv_stat + SR_LENGTH + 1
            pla
            sta         srv_stat + SR_LENGTH
            clc
            rts

; srv_stat empty, but for its device
e_blank:
            ldx         #SR_SIZE - 1
:
            stz         srv_stat,X
            dex
            bpl         :-
            lda         #'e'
            sta         srv_stat + SR_DEV
            rts

; ****************************************************************************
; #p: the tasks, a directory each (its id: the task)

h_procs:
            cmp         #DYN_FIND
            beq         @find
            cmp         #DYN_IDNAME
            beq         @idname
            stz         tk                                  ; DYN_NAME: the srv_k-th task in use
            ldx         z:srv_k
            stx         cnt
@task:
            lda         tk
            cmp         #16
            bcs         @none
            jsr         in_use
            bcs         @next
            lda         cnt
            beq         @this
            dec         cnt
@next:
            inc         tk
            bra         @task

@this:
            ldx         tk
            jsr         task_name
            lda         tk
            clc
            rts

@none:
            sec
            rts

@idname:
            jsr         task_name
            clc
            rts

@find:                                                      ; The number at srv_p, a task in use
            lda         z:srv_p
            sta         pt
            lda         z:srv_p + 1
            sta         pt + 1
            stz         tk
            ldy         #0
@digit:
            lda         (pt),Y
            beq         @end
            cmp         #'/'
            beq         @end
            sec
            sbc         #'0'
            cmp         #10
            bcs         @noent
            sta         cnt
            lda         tk                                  ; * 10, + the digit
            asl
            asl
            clc
            adc         tk
            asl
            clc
            adc         cnt
            sta         tk
            iny
            cpy         #3
            bcc         @digit
            bra         @noent

@end:
            tya
            beq         @noent
            lda         tk
            cmp         #16
            bcs         @noent
            jsr         in_use
            bcs         @noent
            lda         tk
            clc
            rts

@noent:
            lda         #E_NOENT
            sec
            rts

; C = 0 if task .A is in use (its TASKINFO in info).  Keeps tk
in_use:
            pha
            LDR         r0, info
            pla
            jsr         TASKINFO
            bcs         @done
            lda         info + TI_STATE                     ; (0: free)
            beq         @free
            clc
@done:
            rts

@free:
            sec
            rts

; Task .X's name in /proc: its number, in decimal
task_name:
            ldy         #0
            txa
            cmp         #10
            bcc         :+
            pha
            lda         #'1'
            sta         srv_dname
            pla
            sbc         #10                                 ; (C = 1)
            iny
:
            ora         #'0'
            sta         srv_dname,Y
            lda         #0
            sta         srv_dname + 1,Y
            rts

; status: "NAME STATE PARENT CPU GROUP" (the parent - for none; the CPU time in ticks, its low 16 bits)
gen_status:
            lda         z:srv_id
            jsr         in_use
            bcs         @gone
            lda         #<(info + TI_NAME)
            ldx         #>(info + TI_NAME)
            jsr         srv_tputs
            jsr         space
            lda         #STATES                             ; ("stopped", whatever its state)
            bit         info + TI_FLAGS
            bmi         :+
            lda         info + TI_STATE
            cmp         #STATES
            bcc         :+
            lda         #0
:
            asl
            tax
            lda         state_words,X
            pha
            lda         state_words + 1,X
            tax
            pla
            jsr         srv_tputs
            jsr         space
            lda         info + TI_PARENT
            bpl         :+
            lda         #'-'
            jsr         srv_tputc
            bra         :++
:
            ldx         #0
            jsr         srv_tputdec
:
            jsr         space
            lda         info + TI_CPU
            ldx         info + TI_CPU + 1
            jsr         srv_tputdec
            jsr         space
            lda         info + TI_GROUP
            ldx         #0
            jsr         srv_tputdec
            lda         #LF
            jsr         srv_tputc
            clc
            rts

@gone:
            lda         #E_SRCH
            sec
            rts

space:
            lda         #' '
            jmp         srv_tputc

; args: its arguments, a space between each (TASKREAD)
gen_args:
            LDR         r0, chunk
            lda         z:srv_id
            ldx         #TR_ARGS
            jsr         TASKREAD
            bcs         @done
            ldy         #0
@arg:
            lda         chunk,Y                             ; (An empty one: the end)
            beq         @end
            cpy         #0
            beq         @char
            lda         #' '
            jsr         srv_tputc
@char:
            cpy         #ARGS_MAX
            bcs         @end
            lda         chunk,Y
            iny
            cmp         #0
            beq         @arg
            jsr         srv_tputc
            bra         @char

@end:
            lda         #LF
            jsr         srv_tputc
            clc
@done:
            rts

; cwd: its current directory (TASKREAD)
gen_cwd:
            LDR         r0, chunk
            lda         z:srv_id
            ldx         #TR_CWD
            jsr         TASKREAD
            bcs         @done
            lda         #<chunk
            ldx         #>chunk
            jsr         srv_tputs
            lda         #LF
            jsr         srv_tputc
            clc
@done:
            rts

; May the client have task srv_id's memory and registers?  Not the kernel task's, nor a driver's (NOTE's rule; one
; user, so any other task's, as Plan 9's owner may).  OUT: C = 0; or C = 1, .A = E_PERM, E_SRCH
proc_may:
            lda         z:srv_id
            beq         @perm
            jsr         in_use
            bcs         @srch
            lda         info + TI_FLAGS
            and         #TI_DRIVER
            bne         @perm
            clc
            rts

@srch:
            lda         #E_SRCH
            sec
            rts

@perm:
            lda         #E_PERM
            sec
            rts

; mem: task srv_id's 64K as it sees it: its task RAM, and its RAM bank and paged ROM bank as it has them selected
; (TASKMEM); the BIOS ROM's core (its own code's: a program runs with the resident page); zeros for the I/O area.  A read or a
; write takes what's in one of those, MBUF bytes at most (the rest in the next request: the kernel's READ ends at a
; short count, and cat and cp read on); a write to a ROM, or the I/O area: E_PERM.  Past $FFFF: the end
h_mem:
            cmp         #R_OPEN
            bne         :+
            jmp         proc_may                            ; (The open: who may)
:
            jsr         rw_req
            bcc         :+
            clc
            rts
:
            lda         TASK_INBOX + RQ_OFFSET + 2          ; Past $FFFF: the end
            ora         TASK_INBOX + RQ_OFFSET + 3
            beq         :+
            clc
            rts
:
            ldx         #>$A000                             ; n: its area's end: RAM to $A000, the paged ROM to
            lda         TASK_INBOX + RQ_OFFSET + 1          ;   $E000, the BIOS ROM to $FF00, the I/O area to the
            cmp         #>$A000                             ;   end (0)
            bcc         @end
            ldx         #>$E000
            cmp         #>$E000
            bcc         @end
            ldx         #>$FF00
            cmp         #>$FF00
            bcc         @end
            ldx         #0
@end:
            stz         n
            stx         n + 1
            sec                                             ; m: what this time
            lda         n
            sbc         TASK_INBOX + RQ_OFFSET
            sta         m
            lda         n + 1
            sbc         TASK_INBOX + RQ_OFFSET + 1
            sta         m + 1
            jsr         clip
            lda         TASK_INBOX + RQ_OFFSET + 1
            cmp         #>$A000
            bcc         @ram
            lda         rq                                  ; The ROMs and the I/O area: not written
            cmp         #R_WRITE
            beq         @perm
            lda         TASK_INBOX + RQ_OFFSET + 1
            cmp         #>$E000
            bcs         @bios
            MOVR        r1, TASK_INBOX + RQ_OFFSET          ; Its paged ROM bank: TASKMEM
            ldx         #TM_READ
            jsr         taskmem
            bcs         @done
            jmp         mem_out

@ram:
            MOVR        r1, TASK_INBOX + RQ_OFFSET          ; Its RAM, and its bank: TASKMEM
            jmp         mem_rw

@bios:                                                      ; The BIOS ROM's core (this task's, too), then zeros
            MOVR        r0, TASK_INBOX + RQ_OFFSET
            LDR         r1, mbuf
            MOVR        r2, m
@byte:
            lda         r2
            ora         r2 + 1
            beq         @read
            lda         #0
            ldx         r0 + 1
            cpx         #>$FF00
            bcs         :+
            lda         (r0)
:
            sta         (r1)
            jsr         adv0
            jsr         adv1
            lda         r2
            bne         :+
            dec         r2 + 1
:
            dec         r2
            bra         @byte

@read:
            jmp         mem_out

@perm:
            lda         #E_PERM
            sec
@done:
            rts

; ram: task srv_id's RAM banks, by its bank numbers: offset b * $2000 + o is byte o of its bank b (module m's banks
; are $m0-$mF: the good modules', BANKS), through TASKMEM's TM_BANK, in one bank at a time (MBUF bytes at most).
; Past the last good module's banks: the end (a write: E_RANGE); a bank on a module that's bad or missing: E_NOENT
h_ram:
            cmp         #R_OPEN
            bne         :+
            jmp         proc_may                            ; (The open: who may)
:
            jsr         rw_req
            bcc         :+
            clc
            rts
:
            lda         TASK_INBOX + RQ_OFFSET + 3          ; Its bank: bits 13-20 of the offset
            bne         @past
            lda         TASK_INBOX + RQ_OFFSET + 2
            cmp         #$20
            bcs         @past
            asl
            asl
            asl
            sta         cnt
            lda         TASK_INBOX + RQ_OFFSET + 1
            lsr
            lsr
            lsr
            lsr
            lsr
            ora         cnt
            sta         r3                                  ; (TASKMEM's bank)
            lsr                                             ; Its module: good?  Past the last good one: the end
            lsr
            lsr
            lsr
            sta         cnt
            jsr         BANKS                               ; (r0: the good modules, a bit each)
            ldx         cnt
            jsr         mod_bit                             ; (Z = 0: good)
            bne         @good
            ldx         cnt
@later:
            inx                                             ; (A good one after it: E_NOENT)
            cpx         #16
            bcs         @past
            jsr         mod_bit
            beq         @later
            lda         #E_NOENT
            sec
            rts

@past:
            lda         rq
            cmp         #R_WRITE
            beq         :+
            clc                                             ; (A read: the end)
            rts
:
            lda         #E_RANGE
            sec
            rts

@good:
            lda         TASK_INBOX + RQ_OFFSET              ; Its address in the bank window ...
            sta         r1
            lda         TASK_INBOX + RQ_OFFSET + 1
            and         #>(BANK_SIZE - 1)
            ora         #>BANK_WINDOW
            sta         r1 + 1
            sec                                             ;   and m: to the bank's end
            lda         #<(BANK_WINDOW + BANK_SIZE)
            sbc         r1
            sta         m
            lda         #>(BANK_WINDOW + BANK_SIZE)
            sbc         r1 + 1
            sta         m + 1
            jsr         clip
            lda         #TM_BANK                            ; (mem_rw: TM_BANK with it)
            bra         mem_rw2

; A read or a write of m bytes of task srv_id's at r1 (r3: the bank, with TM_BANK in .A), through mbuf
mem_rw:
            lda         #0
mem_rw2:
            sta         cnt
            lda         rq
            cmp         #R_WRITE
            beq         @write
            ldx         cnt                                 ; TM_READ
            jsr         taskmem
            bcs         @done
            jmp         mem_out

@write:
            LDR         r0, mbuf                            ; The client's bytes, then TM_WRITE
            MOVR        r1, TASK_INBOX + RQ_BUF
            MOVR        r2, m
            jsr         CLIENT_READ
            lda         TASK_INBOX + RQ_OFFSET              ; (r1 again: as it was)
            sta         r1
            lda         TASK_INBOX + RQ_OFFSET + 1
            bit         cnt
            bpl         :+
            and         #>(BANK_SIZE - 1)
            ora         #>BANK_WINDOW
:
            sta         r1 + 1
            lda         cnt
            ora         #TM_WRITE
            tax
            jsr         taskmem
            bcs         @done
            MOVR        TASK_INBOX + RQ_DONE, m
            clc
@done:
            rts

; Z = 0 if module .X is a good one (bit .X of r0: BANKS's).  Keeps .X
mod_bit:
            lda         r0
            cpx         #8
            bcc         :+
            lda         r0 + 1
:
            phx
            pha
            txa
            and         #7
            tax
            pla
:
            dex
            bmi         :+
            lsr
            bra         :-
:
            plx
            and         #1
            rts

; mem's and ram's request, .A: C = 0, R_READ or R_WRITE (rq it, RQ_DONE 0); C = 1, another (nothing to do)
rw_req:
            cmp         #R_READ
            beq         :+
            cmp         #R_WRITE
            beq         :+
            sec
            rts
:
            sta         rq
            stz         TASK_INBOX + RQ_DONE
            stz         TASK_INBOX + RQ_DONE + 1
            clc
            rts

; m = m, the count asked and MBUF at most
clip:
            lda         TASK_INBOX + RQ_COUNT               ; The count asked, if less
            cmp         m
            lda         TASK_INBOX + RQ_COUNT + 1
            sbc         m + 1
            bcs         :+
            MOVR        m, TASK_INBOX + RQ_COUNT
:
            lda         m + 1                               ; MBUF at most
            cmp         #>MBUF
            bcc         @done
            bne         @max
            lda         m
            beq         @done
@max:
            LDR         m, MBUF
@done:
            rts

; TASKMEM, .X its flags: m bytes between mbuf and task srv_id's at r1 (r3: its bank)
taskmem:
            LDR         r0, mbuf
            MOVR        r2, m
            lda         z:srv_id
            jmp         TASKMEM

; mbuf's m bytes to the client: RQ_DONE
mem_out:
            LDR         r0, mbuf
            MOVR        r1, TASK_INBOX + RQ_BUF
            MOVR        r2, m
            jsr         CLIENT_WRITE
            MOVR        TASK_INBOX + RQ_DONE, m
            clc
            rts

; r0, r1 on a byte
adv0:
            inc         r0
            bne         :+
            inc         r0 + 1
:
            rts

adv1:
            inc         r1
            bne         :+
            inc         r1 + 1
:
            rts

; regs: its registers as it was switched out (the frame it left: TASKREAD's TR_FRAME) and its bank registers, in
; hex: "PC=A2FA A=00 X=66 Y=34 S=FD P=36 W=00 U=00 RAM=00 ROM=05".  (A task in a call is shown as it was when it
; was last switched out)
gen_regs:
            jsr         proc_may
            bcs         @done
            LDR         r0, chunk
            lda         z:srv_id
            ldx         #TR_FRAME
            jsr         TASKREAD
            bcs         @done
            ldx         #0
@reg:
            stx         cnt
            lda         reg_name_lo,X
            pha
            lda         reg_name_hi,X
            tax
            pla
            jsr         srv_tputs
            ldx         cnt
            ldy         reg_at,X
            lda         chunk,Y
            jsr         hex2
            ldx         cnt
            inx
            cpx         #REGS_N
            bcc         @reg
            lda         #LF
            jsr         srv_tputc
            clc
@done:
            rts

; .A as two hex digits
hex2:
            pha
            lsr
            lsr
            lsr
            lsr
            jsr         @digit
            pla
            and         #$0F
@digit:
            cmp         #10
            bcc         :+
            adc         #'A' - '0' - 10 - 1                 ; (C = 1)
:
            adc         #'0'
            jmp         srv_tputc

; kmesg: the kernel's messages (KMESG), the read's part at its offset, through etext; a write's bytes onto them
; (KLOG: on the serial port too, till a driver has it), an LF with no CR before it as CR LF, as the kernel's lines end
h_kmesg:
            cmp         #R_READ
            beq         @read
            cmp         #R_WRITE
            beq         @write
            clc
            rts

@write:
            MOVR        m, TASK_INBOX + RQ_COUNT            ; m: its bytes (IO_UNIT at most: the rest asked again)
            lda         m + 1
            cmp         #>IO_UNIT
            bcc         :+
            LDR         m, IO_UNIT
:
            LDR         r0, etext
            MOVR        r1, TASK_INBOX + RQ_BUF
            MOVR        r2, m
            jsr         CLIENT_READ
            MOVR        TASK_INBOX + RQ_DONE, m
            LDR         n, etext
@byte:
            lda         m
            ora         m + 1
            beq         @written
            lda         (n)
            cmp         #LF
            bne         :+
            ldx         kmesg_last
            cpx         #CR
            beq         :+
            lda         #CR
            jsr         KLOG
            lda         #LF
:
            sta         kmesg_last
            jsr         KLOG
            inc         n
            bne         :+
            inc         n + 1
:
            lda         m
            bne         :+
            dec         m + 1
:
            dec         m
            bra         @byte
@written:
            clc
            rts

@read:

:
            stz         TASK_INBOX + RQ_DONE
            stz         TASK_INBOX + RQ_DONE + 1
            lda         TASK_INBOX + RQ_OFFSET + 2          ; (Past 64K: nothing)
            ora         TASK_INBOX + RQ_OFFSET + 3
            beq         :+
            clc
            rts

:
            MOVR        m, TASK_INBOX + RQ_COUNT            ; m: the most (IO_UNIT)
            lda         m + 1
            cmp         #>IO_UNIT
            bcc         :+
            LDR         m, IO_UNIT
:
            LDR         r0, etext
            MOVR        r1, m
            MOVR        r2, TASK_INBOX + RQ_OFFSET
            jsr         KMESG
            bcs         @done
            sec                                             ; n: what it copied (those held from the offset, m at
            sbc         TASK_INBOX + RQ_OFFSET              ;   most)
            sta         n
            txa
            sbc         TASK_INBOX + RQ_OFFSET + 1
            sta         n + 1
            bcc         @end
            ora         n
            beq         @end
            lda         m
            cmp         n
            lda         m + 1
            sbc         n + 1
            bcs         :+
            MOVR        n, m
:
            LDR         r0, etext                           ; To the client
            MOVR        r1, TASK_INBOX + RQ_BUF
            MOVR        r2, n
            jsr         CLIENT_WRITE
            MOVR        TASK_INBOX + RQ_DONE, n
@end:
            clc
@done:
            rts

; env: its environment, "name=value" a line each (a 0 in a value, after an rc list's word, as a space, but at its
; end).  An environment may be ENV_MAX bytes, so each read makes the text from the start again and keeps only its
; own part (et_*), reading the environment a part at a time (TASKREAD's TR_ENVAT, into ebuf: eb_*)
h_penv:
            cmp         #R_READ
            beq         :+
            clc
            rts

:
            stz         TASK_INBOX + RQ_DONE
            stz         TASK_INBOX + RQ_DONE + 1
            lda         TASK_INBOX + RQ_OFFSET + 2          ; (Past 64K: nothing)
            ora         TASK_INBOX + RQ_OFFSET + 3
            bne         @end
            MOVR        et_want, TASK_INBOX + RQ_OFFSET
            MOVR        m, TASK_INBOX + RQ_COUNT            ; m: the most (IO_UNIT)
            lda         m + 1
            cmp         #>IO_UNIT
            bcc         :+
            LDR         m, IO_UNIT
:
            jsr         env_text
            bcs         @done
            lda         et_out
            ora         et_out + 1
            beq         @end
            LDR         r0, etext                           ; To the client
            MOVR        r1, TASK_INBOX + RQ_BUF
            MOVR        r2, et_out
            jsr         CLIENT_WRITE
            MOVR        TASK_INBOX + RQ_DONE, et_out
@end:
            clc
@done:
            rts

; Task srv_id's environment (each variable its name's length, its name, its value's length (2), its value; a 0
; after the last) as text, the part from et_want (m bytes at most) in etext (et_out).  OUT: C = 0; or C = 1, .A =
; the error (TASKREAD's)
env_text:
            stz         et_pos
            stz         et_pos + 1
            stz         et_out
            stz         et_out + 1
            stz         eb_pos
            stz         eb_pos + 1
            stz         eb_at
            stz         eb_at + 1
            stz         eb_n
            stz         eb_n + 1
@var:
            jsr         eb_get                              ; Its name's length (0, or none: the end)
            bcs         @stop
            beq         @end
            tax
@name:
            jsr         eb_get
            bcs         @stop
            jsr         et_put
            bcs         @end
            dex
            bne         @name
            lda         #'='
            jsr         et_put
            bcs         @end
            jsr         eb_get                              ; Its value's length ...
            bcs         @stop
            sta         n
            jsr         eb_get
            bcs         @stop
            sta         n + 1
@value:                                                     ;   and its value
            lda         n
            ora         n + 1
            beq         @line
            jsr         eb_get
            bcs         @stop
            bne         @put
            lda         n + 1                               ; (A 0: a space; at its end, nothing: rc ends each
            bne         :+                                  ;   word of a list with one)
            lda         n
            cmp         #1
            beq         @next
:
            lda         #' '
@put:
            jsr         et_put
            bcs         @end
@next:
            lda         n
            bne         :+
            dec         n + 1
:
            dec         n
            bra         @value

@line:
            lda         #LF
            jsr         et_put
            bcc         @var
@end:
            clc
            rts

@stop:
            tay                                             ; (.A = 0: its end; else an error, C = 1)
            beq         @end
            rts

; The text's next byte, .A: kept in etext if it's in the read's part.  OUT: C = 1 when the part's full.  Keeps .X
et_put:
            ldy         et_pos + 1                          ; Before the part: counted only
            cpy         et_want + 1
            bne         :+
            ldy         et_pos
            cpy         et_want
:
            bcc         @count
            ldy         et_out + 1                          ; The part full?
            cpy         m + 1
            bne         :+
            ldy         et_out
            cpy         m
:
            bcs         @rts
            pha                                             ; etext + et_out
            clc
            lda         #<etext
            adc         et_out
            sta         r0
            lda         #>etext
            adc         et_out + 1
            sta         r0 + 1
            pla
            sta         (r0)
            inc         et_out
            bne         @count
            inc         et_out + 1
@count:
            inc         et_pos
            bne         :+
            inc         et_pos + 1
:
            clc
@rts:
            rts

; The environment's next byte, .A (Z: 0), read from ebuf, a part (EBUF bytes) fetched when it's run out.  OUT: C =
; 0; or C = 1: none (past its bytes in use: .A = 0; or TASKREAD's error, .A).  Keeps .X
eb_get:
            sec                                             ; Past ebuf's part?
            lda         eb_pos
            sbc         eb_at
            sta         r1
            lda         eb_pos + 1
            sbc         eb_at + 1
            sta         r1 + 1
            lda         r1
            cmp         eb_n
            lda         r1 + 1
            sbc         eb_n + 1
            bcc         @have
            phx                                             ; The part from eb_pos
            MOVR        eb_at, eb_pos
            LDR         r0, ebuf
            LDR         r1, EBUF
            MOVR        r2, eb_pos
            lda         z:srv_id
            ldx         #TR_ENVAT
            jsr         TASKREAD
            bcs         @error
            sta         eb_used
            stx         eb_used + 1
            plx
            sec                                             ; eb_n: what it copied (the used from eb_at, EBUF at
            lda         eb_used                             ;   most)
            sbc         eb_at
            sta         eb_n
            lda         eb_used + 1
            sbc         eb_at + 1
            sta         eb_n + 1
            bcc         @none
            ora         eb_n
            beq         @none
            lda         eb_n                                ; (EBUF at most)
            cmp         #<EBUF
            lda         eb_n + 1
            sbc         #>EBUF
            bcc         :+
            LDR         eb_n, EBUF
:
            stz         r1
            stz         r1 + 1
@have:
            clc                                             ; ebuf + (eb_pos - eb_at)
            lda         #<ebuf
            adc         r1
            sta         r0
            lda         #>ebuf
            adc         r1 + 1
            sta         r0 + 1
            inc         eb_pos
            bne         :+
            inc         eb_pos + 1
:
            lda         (r0)
            clc
            rts

@error:
            plx
            sec
            rts

@none:
            lda         #0
            sec
            rts

; note: a note to the task, written by its name (interrupt, kill, hangup, alarm) or number (1-31): NOTE_POST
h_pnote:
            cmp         #R_WRITE
            beq         :+
            clc
            rts

:
            lda         TASK_INBOX + RQ_COUNT + 1           ; Its text: 15 bytes at most
            bne         @inval
            lda         TASK_INBOX + RQ_COUNT
            beq         @inval
            cmp         #16
            bcs         @inval
            sta         m
            sta         r2
            stz         r2 + 1
            LDR         r0, chunk
            MOVR        r1, TASK_INBOX + RQ_BUF
            jsr         CLIENT_READ
            ldx         m                                   ; (A new line at its end: off)
            stz         chunk,X
            dex
            lda         chunk,X
            cmp         #LF
            bne         :+
            stz         chunk,X
:
            lda         chunk                               ; A number?
            sec
            sbc         #'0'
            cmp         #10
            bcc         @number
            ldx         #NOTES_N - 1                        ; A name?
@name:
            lda         note_name_lo,X
            sta         pt
            lda         note_name_hi,X
            sta         pt + 1
            ldy         #$FF
:
            iny
            lda         chunk,Y
            cmp         (pt),Y
            bne         :+
            cmp         #0
            bne         :-
            lda         note_num,X                          ; (The same)
            bra         @post
:
            dex
            bpl         @name
@inval:
            lda         #E_INVAL
            sec
            rts

@number:                                                    ; 1-31: one digit or two
            sta         cnt
            lda         chunk + 1
            beq         @one
            sec
            sbc         #'0'
            cmp         #10
            bcs         @inval
            ldx         chunk + 2
            bne         @inval
            tax                                             ; (cnt * 10 + it)
            lda         cnt
            asl
            asl
            clc
            adc         cnt
            asl
            sta         cnt
            txa
            clc
            adc         cnt
            sta         cnt
@one:
            lda         cnt
            beq         @inval
            cmp         #32
            bcs         @inval
@post:
            tax
            lda         z:srv_id
            jsr         NOTE_POST
            bcs         @done
            MOVR        TASK_INBOX + RQ_DONE, TASK_INBOX + RQ_COUNT
            clc
@done:
            rts

; ns: its namespace, as the binds and mounts that make it, a line each (made anew by a read from its start)
h_ns:
            cmp         #R_READ
            beq         :+
            clc
            rts

:
            jsr         at_start
            bne         ns_send
            jsr         ns_make
            bcc         ns_send
            rts

; fd: its current directory, then its open files, a line each, Plan 9's way: "N MODE #D OFFSET NAME" (its fd, r, w
; or rw, its server's device letter, its offset, the name it was opened by: TASKREAD's TR_FD).  Made into nsbuf at
; a read from the start, as ns is
h_fd:
            cmp         #R_READ
            beq         :+
            clc
            rts

:
            jsr         at_start
            bne         ns_send
            jsr         fd_make
            bcc         ns_send
            rts

; Is the text to be made: the read's from the file's start, or nsbuf's text is another task's or file's (two read at
; once)?  OUT: Z = 1 yes
at_start:
            lda         z:srv_e
            ldx         z:srv_id
            cmp         nsfile
            bne         @other
            cpx         nstask
            bne         @other
            lda         TASK_INBOX + RQ_OFFSET
            ora         TASK_INBOX + RQ_OFFSET + 1
            ora         TASK_INBOX + RQ_OFFSET + 2
            ora         TASK_INBOX + RQ_OFFSET + 3
            rts

@other:
            sta         nsfile
            stx         nstask
            lda         #0
            rts

; nsbuf's text (nslen bytes), from the read's offset, to the client
ns_send:
            MOVR        n, nslen
            jsr         img_left                            ; m: what to send
            lda         m
            ora         m + 1
            beq         @end
            clc                                             ; From the text at the offset, to the client
            lda         #<nsbuf
            adc         TASK_INBOX + RQ_OFFSET
            sta         r0
            lda         #>nsbuf
            adc         TASK_INBOX + RQ_OFFSET + 1
            sta         r0 + 1
            MOVR        r1, TASK_INBOX + RQ_BUF
            MOVR        r2, m
            jsr         CLIENT_WRITE
            MOVR        TASK_INBOX + RQ_DONE, m
@end:
            clc
@done:
            rts

; Task srv_id's namespace: its entries into nse (NSINFO's), then its text into nsbuf (nslen): each mount point's
; union, at its first entry.  OUT: C = 0; or C = 1, .A = the error
ns_make:
            stz         nsn
            stz         nslen
            stz         nslen + 1
@get:
            lda         nsn
            cmp         #NS_N
            bcs         @got
            jsr         ns_at
            lda         z:srv_id
            ldx         nsn
            jsr         NSINFO
            bcs         @end
            inc         nsn
            bra         @get

@end:
            cmp         #E_RANGE                            ; (The last: E_RANGE)
            beq         @got
            sec
            rts

@got:
            lda         nsn                                 ; (The kernel gives entries from its table's top: the
            sta         nsi                                 ;   last first, so the first made is the last here)
@entry:
            lda         nsi
            beq         @done
            dec         nsi
            jsr         ns_seen
            bcs         @entry
            jsr         ns_union
            bra         @entry

@done:
            clc
            rts

; r0 = entry .A of nse
ns_at:
            tax
            LDR         r0, nse
:
            cpx         #0
            beq         :+
            clc
            lda         r0
            adc         #NI_SIZE
            sta         r0
            bcc         @on
            inc         r0 + 1
@on:
            dex
            bra         :-
:
            rts

; Has entry nsi's mount point an entry after it (made before it)?  OUT: C = 1 if so
ns_seen:
            lda         nsi
            sta         nsj
@j:
            inc         nsj
            lda         nsj
            cmp         nsn
            bcs         @no
            jsr         ns_same
            beq         @yes
            bra         @j

@no:
            clc
            rts

@yes:
            sec
            rts

; Have entries nsi and nsj the same mount point?  OUT: Z = 1 if so; r0 = entry nsi, r1 = entry nsj
ns_same:
            lda         nsj
            jsr         ns_at
            MOVR        r1, r0
            lda         nsi
            jsr         ns_at
            ldy         #NI_FROM
:
            lda         (r0),Y
            cmp         (r1),Y
            bne         @done
            cmp         #0
            beq         @done
            iny
            bne         :-
@done:
            rts

; Entry nsi's union, its members in their order (NI_SEQ, lowest first): a line each
ns_union:
            stz         nsfirst                             ; (0: none said yet)
@pick:
            lda         #$FF                                ; The next: the lowest place after the last said
            sta         nsbest
            stz         nsj
@cand:
            lda         nsj
            cmp         nsn
            bcs         @chosen
            jsr         ns_same
            bne         @next
            ldy         #NI_SEQ
            lda         (r1),Y
            ldx         nsfirst
            beq         :+
            cmp         nsseq
            beq         @next
            bcc         @next
:
            ldx         nsbest
            bmi         @take
            cmp         nsbseq
            bcs         @next
@take:
            sta         nsbseq
            lda         nsj
            sta         nsbest
@next:
            inc         nsj
            bra         @cand

@chosen:
            lda         nsbest
            bmi         @done
            jsr         ns_line
            lda         nsbseq
            sta         nsseq
            lda         #1
            sta         nsfirst
            bra         @pick

@done:
            rts

; Entry .A's line: "bind [-ac] '#Dspec/path' old", or for a device with a spec and no path, "mount [-ac] '#D'
; old spec" (-a: not the union's first; -c: MCREATE; -z: MCOMPRESS)
ns_line:
            jsr         ns_at
            stz         nsm
            ldy         #NI_PATH
            lda         (r0),Y
            bne         @bind
            ldy         #NI_SPEC
            lda         (r0),Y
            beq         @bind
            inc         nsm                                 ; (A mount)
            LDR         r1, s_mount
            bra         :+

@bind:
            LDR         r1, s_bind
:
            jsr         ns_s
            ldy         #NI_FLAGS                           ; Its flags
            lda         (r0),Y
            and         #MCREATE | MCOMPRESS
            ora         nsfirst
            beq         @dev
            LDR         r1, s_dash
            jsr         ns_s
            lda         nsfirst
            beq         :+
            lda         #'a'
            jsr         ns_c
:
            ldy         #NI_FLAGS
            lda         (r0),Y
            pha
            and         #MCREATE
            beq         :+
            lda         #'c'
            jsr         ns_c
:
            pla
            and         #MCOMPRESS
            beq         @dev
            lda         #'z'
            jsr         ns_c
@dev:
            LDR         r1, s_qhash                         ; '#D ...
            jsr         ns_s
            ldy         #NI_DEV
            lda         (r0),Y
            jsr         ns_c
            lda         nsm
            bne         @old
            lda         #NI_SPEC                            ;   (a bind's: its spec and path)
            jsr         ns_r1
            jsr         ns_s
            ldy         #NI_PATH
            lda         (r0),Y
            beq         @old
            ldy         #NI_DEV                             ;   (#/'s root: no / between)
            lda         (r0),Y
            cmp         #'/'
            bne         :+
            ldy         #NI_SPEC
            lda         (r0),Y
            beq         :++
:
            lda         #'/'
            jsr         ns_c
:
            lda         #NI_PATH
            jsr         ns_r1
            jsr         ns_s
@old:
            lda         #$27                                ; ' old
            jsr         ns_c
            lda         #' '
            jsr         ns_c
            lda         #NI_FROM
            jsr         ns_r1
            jsr         ns_s
            lda         nsm                                 ; (A mount's: its spec)
            beq         @nl
            lda         #' '
            jsr         ns_c
            lda         #NI_SPEC
            jsr         ns_r1
            jsr         ns_s
@nl:
            lda         #LF
; .A onto nsbuf (full: dropped).  Keeps .X, .Y
ns_c:
            pha
            lda         nslen + 1
            cmp         #>NSBUF_MAX
            bcs         @full
            clc
            lda         #<nsbuf
            adc         nslen
            sta         pt
            lda         #>nsbuf
            adc         nslen + 1
            sta         pt + 1
            pla
            sta         (pt)
            inc         nslen
            bne         :+
            inc         nslen + 1
:
            rts

@full:
            pla
            rts

; The string at r1 onto nsbuf.  Keeps .X
ns_s:
            ldy         #0
:
            lda         (r1),Y
            beq         :+
            jsr         ns_c
            iny
            bne         :-
:
            rts

; r3 and r4 (32 bits, low first) onto nsbuf, in decimal.  Modifies .A, .X, r3, r4
ns_dec:
            lda         #0                                  ; (A 0 on the stack: the digits' end)
            pha
@digit:
            ldx         #32                                 ; r3 / 10: the remainder in .A
            lda         #0
:
            asl         r3
            rol         r3 + 1
            rol         r3 + 2
            rol         r3 + 3
            rol         a
            cmp         #10
            bcc         :+
            sbc         #10
            inc         r3
:
            dex
            bne         :--
            clc
            adc         #'0'
            pha
            lda         r3
            ora         r3 + 1
            ora         r3 + 2
            ora         r3 + 3
            bne         @digit
:
            pla
            beq         :+
            jsr         ns_c
            bra         :-
:
            rts

; Task srv_id's fd text into nsbuf (nslen): its current directory, then a line for each open fd.  OUT: C = 0; or
; C = 1, .A = the error
fd_make:
            stz         nslen
            stz         nslen + 1
            LDR         r0, chunk
            lda         z:srv_id
            ldx         #TR_CWD
            jsr         TASKREAD
            bcs         @done
            LDR         r1, chunk
            jsr         ns_s
            lda         #LF
            jsr         ns_c
            stz         nsi                                 ; nsi: the fd
@fd:
            LDR         r0, chunk
            lda         nsi
            sta         r2
            stz         r2 + 1
            lda         z:srv_id
            ldx         #TR_FD
            jsr         TASKREAD
            bcc         @line
            cmp         #E_BADF                             ; (Closed: none)
            beq         @next
            sec
@done:
            rts

@line:
            lda         nsi                                 ; N
            sta         r3
            stz         r3 + 1
            stz         r3 + 2
            stz         r3 + 3
            jsr         ns_dec
            lda         #' '
            jsr         ns_c
            lda         chunk + FI_MODE                     ; r, w or rw
            and         #O_RW_MASK
            cmp         #O_WRITE
            beq         :+
            lda         #'r'
            jsr         ns_c
            lda         chunk + FI_MODE
            and         #O_RW_MASK
            cmp         #O_RDWR
            bne         :++
:
            lda         #'w'
            jsr         ns_c
:
            lda         #' '                                ; #D
            jsr         ns_c
            lda         #'#'
            jsr         ns_c
            lda         chunk + FI_DEV
            jsr         ns_c
            lda         #' '
            jsr         ns_c
            ldx         #3                                  ; The offset
:
            lda         chunk + FI_OFFSET,X
            sta         r3,X
            dex
            bpl         :-
            jsr         ns_dec
            lda         #' '
            jsr         ns_c
            LDR         r1, chunk + FI_NAME                 ; The name
            jsr         ns_s
            lda         #LF
            jsr         ns_c
@next:
            inc         nsi
            lda         nsi
            cmp         #FD_MAX
            beq         :+
            jmp         @fd
:
            clc
            rts

; r1 = r0 + .A
ns_r1:
            clc
            adc         r0
            sta         r1
            lda         r0 + 1
            adc         #0
            sta         r1 + 1
            rts

; ctl: kill, interrupt, note N; stop, start; step, next, break, nobreak (the kernel decides whose: TASKSTOP's and
; TASKSTEP's rules are NOTE's)
c_kill:
            ldx         #NOTE_KILL
            bra         c_post

c_intr:
            ldx         #NOTE_INTERRUPT
            bra         c_post

c_note:
            lda         z:srv_argn
            beq         @inval
            lda         srv_arg + 1
            bne         @inval
            ldx         srv_arg
            bra         c_post

@inval:
            lda         #E_INVAL
            sec
            rts

c_post:
            lda         z:srv_id
            jmp         NOTE_POST

c_stop:
            ldx         #1
            bra         :+

c_start:
            ldx         #0
:
            lda         z:srv_id
            jmp         TASKSTOP

c_step:
            ldx         #TS_STEP
            bra         c_ts

c_next:
            ldx         #TS_NEXT
            bra         c_ts

c_break:
            ldx         #TS_BREAKS
            bra         c_ts

c_nobreak:
            ldx         #TS_NOBREAKS
c_ts:
            lda         z:srv_id
            jmp         TASKSTEP

; ****************************************************************************
; #s: shared segments by name.  A name is kdev's (SG_N of them), its segment attached to kdev, so the segment stays
; while it's named (as a file keeps a disk's blocks); the name's file reads as "N B" (the segment, its banks).  The
; directory is ctl, then the names (SK_DYN: a name's id its slot)

h_segs:
            cmp         #DYN_FIND
            beq         @find
            cmp         #DYN_IDNAME
            beq         @idname
            ldx         #0                                  ; DYN_NAME: the srv_k-th name
            ldy         z:srv_k
@slot:
            lda         sg_seg,X
            cmp         #$FF
            beq         @next
            cpy         #0
            beq         @this
            dey
@next:
            inx
            cpx         #SG_N
            bcc         @slot
            sec
            rts

@this:
            jsr         sg_dname
            txa
            clc
            rts

@idname:
            jsr         sg_dname
            clc
            rts

@find:                                                      ; The name at srv_p (to a / or its end)
            MOVR        sgp, z:srv_p
            jsr         sg_find
            bcs         @noent
            txa
            rts

@noent:
            lda         #E_NOENT
            rts

; A name's file: "N B" (its segment, and its banks: SEG_MAP's, till E_RANGE)
gen_seg:
            ldx         z:srv_id
            lda         sg_seg,X
            cmp         #$FF
            beq         @gone
            pha
            ldx         #0
            jsr         srv_tputdec
            jsr         space
            stz         cnt
@bank:
            pla
            pha
            ldx         cnt
            jsr         SEG_MAP
            bcs         :+
            inc         cnt
            bne         @bank
:
            pla
            lda         cnt
            ldx         #0
            jsr         srv_tputdec
            lda         #LF
            jsr         srv_tputc
            clc
            rts

@gone:
            lda         #E_NOENT
            sec
            rts

; ctl: name NAME N (segment N named: E_EXIST if the name is, E_NOMEM with SG_N names, E_INVAL if there's no
; segment N; kdev attaches to it); free NAME (the name gone, and kdev's hold on the segment if it was its last name)
c_name:
            lda         z:srv_argn
            cmp         #2
            bne         @inval
            lda         srv_arg + 3                         ; (N: a byte)
            bne         @inval
            MOVR        sgp, srv_argp                       ; The name: 1 to SG_NAME - 1 bytes, no /
            ldy         #0
:
            lda         (sgp),Y
            beq         :+
            cmp         #'/'
            beq         @inval
            iny
            cpy         #SG_NAME
            bcc         :-
            bra         @inval
:
            tya
            beq         @inval
            jsr         sg_find
            bcc         @exist
            ldx         #SG_N - 1                           ; A free slot
:
            lda         sg_seg,X
            cmp         #$FF
            beq         :+
            dex
            bpl         :-
            lda         #E_NOMEM
            sec
            rts
:
            stx         tk
            lda         srv_arg + 2                         ; Kdev attached (once, however many names it has)
            jsr         SEG_ATTACH
            bcs         @done
            ldx         tk
            lda         srv_arg + 2
            sta         sg_seg,X
            jsr         sg_at                               ; The name
            ldy         #0
:
            lda         (sgp),Y
            sta         (pt),Y
            beq         :+
            iny
            bra         :-
:
            clc
@done:
            rts

@inval:
            lda         #E_INVAL
            sec
            rts

@exist:
            lda         #E_EXIST
            sec
            rts

c_sfree:
            lda         z:srv_argn
            cmp         #1
            bne         @inval
            MOVR        sgp, srv_argp
            jsr         sg_find
            bcs         @noent
            lda         sg_seg,X                            ; Gone; and kdev's hold, if no other name has it
            sta         cnt
            lda         #$FF
            sta         sg_seg,X
            ldx         #SG_N - 1
:
            lda         sg_seg,X
            cmp         cnt
            beq         @kept
            dex
            bpl         :-
            lda         cnt
            jmp         SEG_DETACH

@kept:
            clc
            rts

@inval:
            lda         #E_INVAL
            sec
            rts

@noent:
            lda         #E_NOENT
            sec
            rts

; The name at sgp (to a / or its end): .X = its slot; or C = 1
sg_find:
            ldx         #0
@slot:
            lda         sg_seg,X
            cmp         #$FF
            beq         @next
            jsr         sg_at
            ldy         #0
@byte:
            lda         (sgp),Y
            cmp         #'/'
            bne         :+
            lda         #0
:
            cmp         (pt),Y
            bne         @next
            cmp         #0
            beq         @found
            iny
            cpy         #SG_NAME
            bcc         @byte
@next:
            inx
            cpx         #SG_N
            bcc         @slot
            sec
            rts

@found:
            clc
            rts

; pt = slot .X's name.  Keeps .X, .Y
sg_at:
            txa
            asl
            asl
            asl
            asl
            clc
            adc         #<sg_name
            sta         pt
            lda         #>sg_name
            adc         #0
            sta         pt + 1
            rts

; Slot .X's name into srv_dname.  Keeps .X
sg_dname:
            jsr         sg_at
            ldy         #SG_NAME - 1
:
            lda         (pt),Y
            sta         srv_dname,Y
            dey
            bpl         :-
            rts

.assert     SG_N * SG_NAME <= 256 .and SG_NAME = 16, error, "sg_at: a slot's name at slot * 16"

; ****************************************************************************
; #r: raw RAM, read only, for init alone (the plan's: the kernel's and init's debugging view).  task: every task's
; RAM, task t's $0000-$7FFF at t * $8000 (TASKMEM; a free task's reads as zeros); shared: the shared banks, ID i's
; at i * $2000 (U and the bank register, a moment: kdev has no irq entry to see them).  A read takes one task's, or
; one bank's, MBUF bytes at most

; (The end of the file: nothing read)
raw_end:
            clc
raw_done:
            rts

h_rtask:
            jsr         raw_req
            bcc         :+
            rts
:
            lda         TASK_INBOX + RQ_OFFSET + 3          ; The task: bits 15-18
            bne         raw_end
            lda         TASK_INBOX + RQ_OFFSET + 2
            cmp         #16 / 2                             ; (16 tasks)
            bcs         raw_end
            sta         tk
            lda         TASK_INBOX + RQ_OFFSET + 1
            asl
            rol         tk
            lda         TASK_INBOX + RQ_OFFSET              ; Its address, and its RAM's end ($8000)
            sta         r1
            lda         TASK_INBOX + RQ_OFFSET + 1
            and         #$7F
            sta         r1 + 1
            stz         n
            lda         #>$8000
            sta         n + 1
            jsr         raw_m
            jsr         GETPID                              ; (Kdev's own: as it is here)
            cmp         tk
            bne         :+
            jsr         raw_copy
            jmp         mem_out
:
            LDR         r0, mbuf
            MOVR        r2, m
            lda         tk
            ldx         #TM_READ
            jsr         TASKMEM
            bcc         :+
            cmp         #E_SRCH                             ; (A free task: zeros)
            bne         raw_done
            jsr         raw_zeros
:
            jmp         mem_out

h_rshared:
            jsr         raw_req
            bcc         :+
            rts
:
            lda         TASK_INBOX + RQ_OFFSET + 3          ; The bank's ID: bits 13-20
            bne         raw_end
            lda         TASK_INBOX + RQ_OFFSET + 2
            cmp         #$20
            bcs         raw_end
            asl
            asl
            asl
            sta         tk
            lda         TASK_INBOX + RQ_OFFSET + 1
            lsr
            lsr
            lsr
            lsr
            lsr
            ora         tk
            sta         tk
            lda         TASK_INBOX + RQ_OFFSET              ; Its address in the window, and the window's end
            sta         r1
            lda         TASK_INBOX + RQ_OFFSET + 1
            and         #>(BANK_SIZE - 1)
            ora         #>BANK_WINDOW
            sta         r1 + 1
            stz         n
            lda         #>(BANK_WINDOW + BANK_SIZE)
            sta         n + 1
            jsr         raw_m
            lda         U_REGISTER                          ; The bank at $8000, a moment
            pha
            lda         RAM_BANK
            pha
            lda         tk
            lsr
            lsr
            lsr
            lsr
            sta         U_REGISTER
            lda         tk
            and         #$0F
            ora         #SHARED_BANK
            sta         RAM_BANK
            jsr         raw_copy
            pla
            sta         RAM_BANK
            pla
            sta         U_REGISTER
            jmp         mem_out

; Its request: an open by init alone, for reading; a read (C = 0, RQ_DONE 0); anything else, nothing (C = 1, .A)
raw_req:
            cmp         #R_OPEN
            bne         @read
            lda         TASK_INBOX + RQ_CLIENT
            cmp         #INIT_TASK
            bne         @perm
            lda         TASK_INBOX + RQ_MODE
            and         #O_RW_MASK
            bne         @perm
            bra         raw_ok                              ; (Nothing more to do)

@perm:
            lda         #E_PERM
            sec
            rts

@read:
            cmp         #R_READ
            bne         raw_ok
            stz         TASK_INBOX + RQ_DONE
            stz         TASK_INBOX + RQ_DONE + 1
            clc
            rts

raw_ok:
            pla                                             ; (Out of the handler: done, no error)
            pla
            clc
            rts

; m = n - r1 (to the area's end), the count asked and MBUF at most
raw_m:
            sec
            lda         n
            sbc         r1
            sta         m
            lda         n + 1
            sbc         r1 + 1
            sta         m + 1
            jmp         clip

; m bytes from r1 into mbuf
raw_copy:
            LDR         r0, mbuf
            MOVR        r2, m
@byte:
            lda         r2
            ora         r2 + 1
            beq         @done
            lda         (r1)
            sta         (r0)
            jsr         adv0
            jsr         adv1
            lda         r2
            bne         :+
            dec         r2 + 1
:
            dec         r2
            bra         @byte

@done:
            rts

; mbuf's m bytes zeros
raw_zeros:
            LDR         r0, mbuf
            MOVR        r2, m
:
            lda         r2
            ora         r2 + 1
            beq         :+
            lda         #0
            sta         (r0)
            jsr         adv0
            lda         r2
            bne         @dec
            dec         r2 + 1
@dec:
            dec         r2
            bra         :-
:
            rts

; ****************************************************************************
; #|: pipes (a fid's aux: its pipe, and $80 for the write end)

h_pipe:
            cmp         #R_OPEN
            beq         p_open
            cmp         #R_DUP
            beq         p_dup
            pha
            lda         srv_fid_aux,X
            and         #$80
            sta         pend
            lda         srv_fid_aux,X
            and         #$7F
            sta         pp
            pla
            cmp         #R_READ
            bne         :+
            jmp         p_read
:
            cmp         #R_WRITE
            bne         :+
            jmp         p_write
:
            cmp         #R_CLUNK
            beq         p_clunk
            clc
            rts

; A new pipe: its read end, or (O_WRITE) its write end
p_open:
            ldy         #PIPE_N - 1
:
            lda         p_used,Y
            beq         :+
            dey
            bpl         :-
            lda         #E_NOMEM
            sec
            rts
:
            sty         pp
            lda         #1
            sta         p_used,Y
            lda         #0
            sta         p_rdl,Y
            sta         p_rdh,Y
            sta         p_wrl,Y
            sta         p_wrh,Y
            sta         p_cntl,Y
            sta         p_cnth,Y
            sta         p_readers,Y
            sta         p_writers,Y
            lda         TASK_INBOX + RQ_MODE                ; Its end
            and         #O_RW_MASK
            cmp         #O_WRITE
            bne         :+
            lda         #$80
:
            and         #$80
            bra         p_end

; R_DUP: the other end of fid .Y's pipe
p_dup:
            lda         srv_fid_aux,Y
            and         #$7F
            sta         pp
            lda         srv_fid_aux,Y
            eor         #$80
            and         #$80
; Fid .X: pipe pp's end .A (counted)
p_end:
            sta         pend
            ora         pp
            sta         srv_fid_aux,X
            ldy         pp
            lda         pend
            bne         :+
            lda         p_readers,Y
            inc         a
            sta         p_readers,Y
            clc
            rts
:
            lda         p_writers,Y
            inc         a
            sta         p_writers,Y
            clc
            rts

; An end closed: the pipe's free once both are; the other end's waiters look again
p_clunk:
            ldy         pp
            lda         pend
            bne         :+
            lda         p_readers,Y
            beq         @done
            dec         a
            sta         p_readers,Y
            bra         @done
:
            lda         p_writers,Y
            beq         @done
            dec         a
            sta         p_writers,Y
@done:
            lda         p_readers,Y
            ora         p_writers,Y
            bne         :+
            lda         #0
            sta         p_used,Y
:
            inc         TASK_EVENT
            clc
            rts

; The pipes' failures
p_broken:
            lda         #E_PIPE
            sec
            rts

p_again:
            lda         #E_AGAIN
            sec
            rts

p_badf:
            lda         #E_BADF
            sec
            rts

; A read: what's there, as far as the buffer's end; nothing and no writer left: the end; nothing: E_AGAIN
p_read:
            lda         pend
            bne         p_badf
            ldy         pp
            lda         p_cntl,Y
            ora         p_cnth,Y
            bne         @some
            stz         TASK_INBOX + RQ_DONE
            stz         TASK_INBOX + RQ_DONE + 1
            lda         p_writers,Y
            bne         p_again
            clc                                             ; (No writer: the end)
            rts

@some:
            lda         p_cntl,Y                            ; m: what's there ...
            sta         m
            lda         p_cnth,Y
            sta         m + 1
            sec                                             ; n: as far as the buffer's end
            lda         #<PIPE_SIZE
            sbc         p_rdl,Y
            sta         n
            lda         #>PIPE_SIZE
            sbc         p_rdh,Y
            sta         n + 1
            jsr         least                               ; n: the least of them and the count
            lda         p_rdl,Y                             ; From the read place
            ldx         p_rdh,Y
            jsr         p_at
            MOVR        r1, TASK_INBOX + RQ_BUF
            MOVR        r2, n
            jsr         CLIENT_WRITE
            ldy         pp
            clc                                             ; The read place on (round), the count down
            lda         p_rdl,Y
            adc         n
            sta         p_rdl,Y
            lda         p_rdh,Y
            adc         n + 1
            and         #>(PIPE_SIZE - 1)
            sta         p_rdh,Y
            sec
            lda         p_cntl,Y
            sbc         n
            sta         p_cntl,Y
            lda         p_cnth,Y
            sbc         n + 1
            sta         p_cnth,Y
            bra         p_done

; A write: as much as there's room for, as far as the buffer's end; no reader left: E_PIPE; no room: E_AGAIN
p_write:
            lda         pend
            beq         @badf
            ldy         pp
            lda         p_readers,Y
            beq         @broken
            sec                                             ; m: the room ...
            lda         #<PIPE_SIZE
            sbc         p_cntl,Y
            sta         m
            lda         #>PIPE_SIZE
            sbc         p_cnth,Y
            sta         m + 1
            ora         m
            bne         @room
            jmp         p_again

@badf:
            jmp         p_badf

@broken:
            jmp         p_broken

@room:
            sec                                             ; n: as far as the buffer's end
            lda         #<PIPE_SIZE
            sbc         p_wrl,Y
            sta         n
            lda         #>PIPE_SIZE
            sbc         p_wrh,Y
            sta         n + 1
            jsr         least
            lda         p_wrl,Y                             ; To the write place
            ldx         p_wrh,Y
            jsr         p_at
            MOVR        r1, TASK_INBOX + RQ_BUF
            MOVR        r2, n
            jsr         CLIENT_READ
            ldy         pp
            clc                                             ; The write place on (round), the count up
            lda         p_wrl,Y
            adc         n
            sta         p_wrl,Y
            lda         p_wrh,Y
            adc         n + 1
            and         #>(PIPE_SIZE - 1)
            sta         p_wrh,Y
            clc
            lda         p_cntl,Y
            adc         n
            sta         p_cntl,Y
            lda         p_cnth,Y
            adc         n + 1
            sta         p_cnth,Y
p_done:
            MOVR        TASK_INBOX + RQ_DONE, n
            inc         TASK_EVENT                          ; (The other end's waiters look again)
            clc
            rts

; n = the least of n, m and the request's count.  Keeps .Y
least:
            lda         m
            cmp         n
            lda         m + 1
            sbc         n + 1
            bcs         :+
            MOVR        n, m
:
            lda         TASK_INBOX + RQ_COUNT
            cmp         n
            lda         TASK_INBOX + RQ_COUNT + 1
            sbc         n + 1
            bcs         :+
            MOVR        n, TASK_INBOX + RQ_COUNT
:
            rts

; r0 = pipe pp's buffer + .A/.X
p_at:
            clc
            adc         #<p_buf
            sta         r0
            txa
            adc         #>p_buf
            sta         r0 + 1
            lda         pp                                  ; + pp * 512
            asl
            clc
            adc         r0 + 1
            sta         r0 + 1
            rts

.assert     PIPE_SIZE = 512, error, "p_at: a pipe's buffer is 512 bytes"

.rodata
zeros:      .res        64, 0
STATES      = 9                                             ; (TASKINFO's states: 0-8; then stopped, TF_STOPPED)
state_words: .word      s_free, s_ready, s_wait, s_call, s_idle, s_new, s_sleep, s_blocked, s_event, s_stopped
s_free:     .byte       "free", 0
s_ready:    .byte       "ready", 0
s_wait:     .byte       "wait", 0
s_call:     .byte       "call", 0
s_idle:     .byte       "idle", 0
s_new:      .byte       "new", 0
s_sleep:    .byte       "sleep", 0
s_blocked:  .byte       "blocked", 0
s_event:    .byte       "event", 0

; ****************************************************************************
; The devices
SRV_TREES:
            .byte       '/'
            .word       tree_root
            .byte       'n'
            .word       tree_null
            .byte       't'
            .word       tree_time
            .byte       'm'
            .word       tree_mods
            .byte       'p'
            .word       tree_procs
            .byte       '|'
            .word       tree_pipe
            .byte       'e'
            .word       tree_env
            .byte       's'
            .word       tree_seg
            .byte       'r'
            .word       tree_raw
.ifdef KDEV_X
.include "kdevxt.inc"                                       ; (The system's own devices' letters and trees)
.endif
            .byte       0

.ifdef KDEV_ROOT
.include "kdevroot.inc"                                     ; (The system's own: tree_root, and the names only it has)
.else
tree_root:
            SRV_ENTRY   s_slash,   $FF, SK_DIR,  0,         SM_READ,            0
            SRV_ENTRY   s_bin,     0,   SK_DIR,  0,         SM_READ,            0
            SRV_ENTRY   s_dev,     0,   SK_DIR,  0,         SM_READ,            0
            SRV_ENTRY   s_env,     0,   SK_DIR,  0,         SM_READ,            0
            SRV_ENTRY   s_proc,    0,   SK_DIR,  0,         SM_READ,            0
            SRV_ENTRY   s_ram,     0,   SK_DIR,  0,         SM_READ,            0
            SRV_ENTRY   s_rom,     0,   SK_DIR,  0,         SM_READ,            0
            SRV_ENTRY   s_sd,      0,   SK_DIR,  0,         SM_READ,            0
            SRV_ENTRY   s_mod,     2,   SK_DIR,  0,         SM_READ,            0     ; (In dev: its mount points)
            SRV_ENTRY   s_seg,     2,   SK_DIR,  0,         SM_READ,            0
            .word       0
.endif
tree_null:
            SRV_ENTRY   s_slash,   $FF, SK_DIR,  0,         SM_READ,            0
            SRV_ENTRY   s_null,    0,   SK_DATA, h_null,    SM_READ | SM_WRITE, 0
            SRV_ENTRY   s_zero,    0,   SK_DATA, h_zero,    SM_READ | SM_WRITE, 0
            SRV_ENTRY   s_kmesg,   0,   SK_DATA, h_kmesg,   SM_READ | SM_WRITE,           0
            .word       0
tree_time:
            SRV_ENTRY   s_slash,   $FF, SK_DIR,  0,         SM_READ,            0
            SRV_ENTRY   s_ticks,   0,   SK_TEXT, gen_ticks, SM_READ,            0
            SRV_ENTRY   s_time,    0,   SK_DATA, h_time,    SM_READ | SM_WRITE, 0
            SRV_ENTRY   s_rtc,     0,   SK_TEXT, gen_rtc,   SM_READ,            0
            .word       0
tree_mods:
            SRV_ENTRY   s_slash,   $FF, SK_DYN,  h_mods,    SM_READ,            1
            SRV_ENTRY   s_slash,   SE_TEMPLATE, SK_DATA, h_image, SM_READ,      0     ; (Each module's file)
            SRV_ENTRY   s_bin,     0,   SK_DYN,  h_bins,    SM_READ,            3     ; bin
            SRV_ENTRY   s_slash,   SE_TEMPLATE, SK_DATA, h_image, SM_READ,      0     ; (Each program's file)
            .word       0
tree_procs:
            SRV_ENTRY   s_slash,   $FF, SK_DYN,  h_procs,   SM_READ,            1
            SRV_ENTRY   s_slash,   SE_TEMPLATE, SK_DIR, 0,  SM_READ,            0     ; (Each task's directory)
            SRV_ENTRY   s_status,  1,   SK_TEXT, gen_status, SM_READ,           0
            SRV_ENTRY   s_ctl,     1,   SK_CTL,  proc_cmds, SM_WRITE,           0
            SRV_ENTRY   s_args,    1,   SK_TEXT, gen_args,  SM_READ,            0
            SRV_ENTRY   s_cwd,     1,   SK_TEXT, gen_cwd,   SM_READ,            0
            SRV_ENTRY   s_fd,      1,   SK_DATA, h_fd,      SM_READ,            0
            SRV_ENTRY   s_ns,      1,   SK_DATA, h_ns,      SM_READ,            0
            SRV_ENTRY   s_env,     1,   SK_DATA, h_penv,    SM_READ,            0
            SRV_ENTRY   s_regs,    1,   SK_TEXT, gen_regs,  SM_READ,            0
            SRV_ENTRY   s_mem,     1,   SK_DATA, h_mem,     SM_READ | SM_WRITE, 0
            SRV_ENTRY   s_ram,     1,   SK_DATA, h_ram,     SM_READ | SM_WRITE, 0
            SRV_ENTRY   s_note,    1,   SK_DATA, h_pnote,   SM_WRITE,           0
            .word       0
tree_seg:
            SRV_ENTRY   s_slash,   $FF, SK_DYN,  h_segs,    SM_READ,            2     ; (Its children: entry 2)
            SRV_ENTRY   s_ctl,     0,   SK_CTL,  seg_cmds,  SM_WRITE,           0
            SRV_ENTRY   s_slash,   SE_TEMPLATE, SK_TEXT, gen_seg, SM_READ,      0     ; (Each name's file)
            .word       0
tree_raw:
            SRV_ENTRY   s_slash,   $FF, SK_DIR,  0,         SM_READ,            0
            SRV_ENTRY   s_task,    0,   SK_DATA, h_rtask,   SM_READ,            0
            SRV_ENTRY   s_shared,  0,   SK_DATA, h_rshared, SM_READ,            0
            .word       0
tree_pipe:
            SRV_ENTRY   s_slash,   $FF, SK_DIR,  0,         SM_READ,            0
            SRV_ENTRY   s_pipe,    0,   SK_DATA, h_pipe,    SM_READ | SM_WRITE, 0
            .word       0
tree_env:
            SRV_ENTRY   s_slash,   $FF, SK_RAW,  h_env,     SM_READ | SM_WRITE, 0
            .word       0
e_reqs:     .byte       R_OPEN, R_CREATE, R_READ, R_WRITE, R_CLUNK, R_STAT, R_REMOVE, R_FLUSH, R_DUP
E_NREQ      = * - e_reqs
e_reqvec:   .word       e_open, e_create, e_read, e_write, e_clunk, e_stat, e_remove, e_ok, e_dup
seg_cmds:
            .word       s_name, c_name
            .word       s_free, c_sfree
            .word       0
proc_cmds:
            .word       s_kill, c_kill
            .word       s_interrupt, c_intr
            .word       s_note, c_note
            .word       s_stop, c_stop
            .word       s_start, c_start
            .word       s_step, c_step
            .word       s_next, c_next
            .word       s_break, c_break
            .word       s_nobreak, c_nobreak
            .word       0
s_slash:    .byte       "/", 0
s_bin:      .byte       "bin", 0
s_dev:      .byte       "dev", 0
s_env:      .byte       "env", 0
s_proc:     .byte       "proc", 0
s_ram:      .byte       "ram", 0
s_rom:      .byte       "rom", 0
s_sd:       .byte       "sd", 0
s_mod:      .byte       "mod", 0
s_null:     .byte       "null", 0
s_zero:     .byte       "zero", 0
s_kmesg:    .byte       "kmesg", 0
s_ticks:    .byte       "ticks", 0
s_time:     .byte       "time", 0
s_rtc:      .byte       "rtc", 0
s_status:   .byte       "status", 0
s_ctl:      .byte       "ctl", 0
s_args:     .byte       "args", 0
s_cwd:      .byte       "cwd", 0
s_fd:       .byte       "fd", 0
s_name:     .byte       "name", 0
s_task:     .byte       "task", 0
s_shared:   .byte       "shared", 0
s_seg:      .byte       "seg", 0
s_ns:       .byte       "ns", 0
s_bind:     .byte       "bind", 0
s_mount:    .byte       "mount", 0
s_dash:     .byte       " -", 0
s_qhash:    .byte       " '#", 0
s_pipe:     .byte       "pipe", 0
s_kill:     .byte       "kill", 0
s_interrupt: .byte      "interrupt", 0
s_note:     .byte       "note", 0
s_stop:     .byte       "stop", 0
s_start:    .byte       "start", 0
s_step:     .byte       "step", 0
s_next:     .byte       "next", 0
s_break:    .byte       "break", 0
s_nobreak:  .byte       "nobreak", 0
s_mem:      .byte       "mem", 0
s_regs:     .byte       "regs", 0
s_hangup:   .byte       "hangup", 0
s_alarm:    .byte       "alarm", 0
note_name_lo: .byte     <s_interrupt, <s_kill, <s_hangup, <s_alarm         ; /proc/N/note's names
note_name_hi: .byte     >s_interrupt, >s_kill, >s_hangup, >s_alarm
note_num:   .byte       NOTE_INTERRUPT, NOTE_KILL, NOTE_HANGUP, NOTE_ALARM
NOTES_N     = * - note_num
s_rpc:      .byte       "PC=", 0                            ; /proc/N/regs's
s_empty:    .byte       0
s_ra:       .byte       " A=", 0
s_rx:       .byte       " X=", 0
s_ry:       .byte       " Y=", 0
s_rs:       .byte       " S=", 0
s_rp:       .byte       " P=", 0
s_rw:       .byte       " W=", 0
s_ru:       .byte       " U=", 0
s_rram:     .byte       " RAM=", 0
s_rrom:     .byte       " ROM=", 0
reg_name_lo: .byte      <s_rpc, <s_empty, <s_ra, <s_rx, <s_ry, <s_rs, <s_rp, <s_rw, <s_ru, <s_rram, <s_rrom
reg_name_hi: .byte      >s_rpc, >s_empty, >s_ra, >s_rx, >s_ry, >s_rs, >s_rp, >s_rw, >s_ru, >s_rram, >s_rrom
reg_at:     .byte       TF_PC + 1, TF_PC, TF_A, TF_X, TF_Y, TF_S, TF_P, TF_W, TF_U, TF_RAM, TF_ROM
REGS_N      = * - reg_at

.ifdef KDEV_X
.include "kdevx.inc"                                        ; (The system's own devices)
.endif

.include "srvlib.s"
