# Topic 19. The University Laboratory's Own Tasks

Shape E (Topic 18) sets tasks that the Companion's lab sheets don't have. This topic gives each one as a short task
to hand out, with notes for you, a model answer, and the rubric to mark the reports by. The labs it uses have their
answers in Topics 11 to 14. The students are second-year programmers, so the answers go further than the school
answers do. Where they disagree with a school answer, it's noted.

## The lab report

Each session ends in a short report of two to four pages, with transcripts. It says what was tried, what the
Hydra said, and what that shows. Mark it on four rows:

| | 4 | 3 | 2 | 1 |
|---|---|---|---|---|
| **Method** | The experiment tests the claim, with a control or a comparison | The experiment works, but tests less than it could | Steps copied from the task, with no design of their own | No experiment, or one that can't show anything |
| **Evidence** | Real transcripts and numbers, repeated where they vary | Real transcripts, once | Results described, not shown | None, or invented |
| **Explanation** | Ties each result to the mechanism, and names the source file that does it | Ties results to the manual's account | Says what happened, not why | Wrong, or missing |
| **Comparison** | Compares with another system, and says what the Hydra's choice costs | Compares with another system | A remark in passing | None |

## Session 1: the reset sequence

**The task.** Section 9.4 describes the start in eight steps. Read the boot log (`cat /dev/kmesg`, or the terminal
emulator started with `--boot`). Match each line of the log to its step, and find the code that does each step.

**Notes.** This session is for seeing a whole system start, in one session. The log is in section 9.4 already, so
the work is in the matching, and in the source. The kernel's start is in `base/kernel/reset.s`, and `init`'s is in
`hydra-os/modules/init/init.s`.

**The answer.** A good report has a table of the eight steps of section 9.4. Each step has its lines from the log
and the file that does it.

- Steps 1 to 6 are the kernel's. They are the reset, every task made ready, the self test (the `POST` and `RAM`
  lines), the interrupts, the drivers and the tick.
- Step 7 is `init`'s. It sets up the console, the RAM disks, the namespace and the windows, and prints the banner.
- Step 8 is the shell.

The best reports notice which steps print nothing, and say how they know the step happened.

## Session 2: a task's address space

**The task.** Start a program in the background. Through `/proc`, look at its registers and its memory. Map the
64K it sees, showing which parts are its own, which are windows onto banks, and which are the system's. Then
explain what keeps one task out of another's RAM, and what doesn't.

**Notes.** The reading is sections 9.2, 9.3 and 19.8, and Appendix F. `xd` has no offset. So a student who wants
one address reads the whole of `mem` into a file and looks there, or uses `db` (Chapter 33). Expect the second
half of the question to divide the class. It's the most important thing this session teaches.

**The answer.** For example:

<!-- if hybasic -->
```session
0:/> sleep 60 &
0:/> cat /proc/3/status
sleep sleep 1 5 3
0:/> cat /proc/3/regs
PC=F672 A=06 X=3F Y=03 S=F9 P=34 W=01 U=00 RAM=00 ROM=04
0:/> xd /proc/3/mem | head -3
0000000  00 04 00 3c e0 2e 00 00 50 03 ce da 38 d8 bd 9b  ...<....P...8...
0000010  03 d8 3e 86 e0 c7 b1 8f a3 0d e3 8f fe bc 2a fe  ..>...........*.
0000020  ef ee 50 03 00 00 00 00 00 00 65 81 6b 81 6c 81  ..P.......e.k.l.
```
<!-- if hylang -->
```session
0:/> sleep 60 &
0:/> cat /proc/3/status
sleep sleep 1 2 3
0:/> cat /proc/3/regs
PC=F672 A=06 X=42 Y=03 S=F9 P=34 W=01 U=00 RAM=00 ROM=04
0:/> xd /proc/3/mem | head -3
0000000  00 04 00 3c e0 2e 00 00 50 03 ce da 38 d8 bd 9b  ...<....P...8...
0000010  03 d8 3e 86 e0 c7 b1 8f a3 0d e3 8f fe bc 2a fe  ..>...........*.
0000020  ef ee 50 03 00 00 00 00 00 00 65 81 6b 81 6c 81  ..P.......e.k.l.
```
<!-- if hyforth -->
```session
0:/> sleep 60 &
0:/> cat /proc/3/status
sleep sleep 1 4 3
0:/> cat /proc/3/regs
PC=F672 A=06 X=3F Y=03 S=F9 P=34 W=01 U=00 RAM=00 ROM=04
0:/> xd /proc/3/mem | head -3
0000000  00 04 00 3c e0 2e 00 00 50 03 ce da 38 d8 bd 9b  ...<....P...8...
0000010  03 d8 3e 86 e0 c7 b1 8f a3 0d e3 8f fe bc 2a fe  ..>...........*.
0000020  ef ee 50 03 00 00 00 00 00 00 65 81 6b 81 6c 81  ..P.......e.k.l.
```
<!-- end if -->

The first two bytes of `mem` are the task's bank registers, at $00 and $01. They agree with `regs`'s `RAM=00` and
`ROM=04`. Bank 4 of the paged ROM is where `toollib` is, the code that `sleep` and the other tools share (`mods` lists it).
Bytes $02 to $21 are its call registers, r0 to r15. The map the report should reach is Appendix F's:

| Addresses | What's there |
|---|---|
| $0000 to $7FFF | The task's own 32K, chosen by T |
| $8000 to $9FFF | A RAM bank |
| $A000 to $DFFF | A paged ROM bank |
| $E000 to $FEFF | The BIOS ROM: a page of it at $E000 to $EFFF, and a page that never changes above it |
| The top | The I/O ports, and the registers T, U, V and W |

What keeps tasks apart is the T register. It chooses which 32K of U7 appears at $0000, so no ordinary address in
one task reaches another task's RAM. The kernel changes T at each switch. `/proc`'s `mem` reaches another task only
through a driver, which asks the kernel to copy (`TASKMEM`, Appendix K).

What doesn't keep them apart is the hardware. The 65C02 has no privileged mode, and the Hydra has no memory
protection. T is at $FFF0, and a program that writes it on purpose can reach any task's memory. HydraOS's design
calls this protection by placement. A stray pointer can only hurt the task's own RAM and banks, but a deliberate
write can do anything. The build checks that HydraOS's own programs never write T, V or W, but nothing checks a
program a student assembles. The design notes in the repository, `docs/design/reimplementation-from-scratch.md`,
say so, and suggest a protection bit for a later Hydra.

> **NOTE:** Topic 16's Set 1, question 10, answers that the kernel changes T at each switch, and HydraOS's own
> programs never write it. That's enough from a school student. Expect this fuller answer from a university one.

## Session 3: the time slice, and the race

### The time slice

**The task.** Measure how long the scheduler lets a task run before it gives another task a turn.

**Notes.** Section 9.3 says there are 200 ticks a second, and that the scheduler decides at each one. The task is to
show it by experiment. One way is a loop that reads the tick count over and over, and counts the times it jumps by
more than one. A jump means another task ran in between. Run it alone, then with one and then two busy programs beside
it.

**The answer.** For example:

<!-- session --cycles 12000 --class none
-->

```session
0:/> lib hydra
0:/> variable last variable gaps
0:/> : look  sys-ticks dup last @ - 1 > if 1 gaps +! then last ! ;
0:/> : probe  0 gaps ! sys-ticks last ! sys-ticks  5000 0 do look loop  sys-ticks swap - . gaps @ . ;
0:/> probe
71 0
0:/> echo 'DO : LOOP' >/ram/spin.bas
0:/> basic /ram/spin.bas &
0:/> probe
144 72
0:/> basic /ram/spin.bas &
0:/> probe
216 72
```

Alone, the probe takes 71 ticks and is never interrupted. With one busy program, it takes twice as long, and loses the
processor 72 times. That's once for each tick it runs. With two, it takes three times as long. It still loses the
processor after every tick it runs, but for two ticks each time. So a task runs for one tick, 5 milliseconds, and then
the next ready task runs. That's a round robin with a slice of one tick.

The source agrees. In `base/kernel/irq.s`, the tick asks for a switch every time. In `base/kernel/sched.s`, the
scheduler takes tasks 1 to 15 in turn, and runs the kernel's task 0 only when nothing else can run. A good report
names the exceptions too:

* A task that waits, for a key or a disk or a lock, gives up the rest of its tick.
* `PREEMPT_OFF` keeps the processor until `PREEMPT_ON` (Appendix K).
* A task in the **foreground** (`TASKFORE`) is picked first whenever it can run, for a few ticks at most, and then
  the others get theirs.

To stop the busy programs afterwards, type `ps`, and `kill` each one.

### The race

**The task.** Run the samples `race`, `chorus`, `philo` and `prodcons` (in `/sd/0/sample/c`). Then read `race`'s
source, `hydra-os/sdk/c/samples/race/race.c` in the repository. Explain why adds are lost without the lock, and how the
lock stops it. What does the lock cost?

**Notes.** This session only reads the race in C. Session 7 writes it in assembly, after Lab 25 has taught the
assembler. `race` takes its numbers of tasks and adds as arguments, and `race 2 200` is quicker to watch.

**The answer.** Each worker reads the shared counter, works a little, and writes the counter back plus one. The
scheduler can stop a task at any tick, including between its read and its write. When it runs again, it writes back
a count that's out of date, and every add the others made in between is lost. The work between the read and the
write is 150 turns of a loop. That makes the window wide, so it happens often.

The fix is a mutex. That's a semaphore made with `SEM_MUTEX`, taken before the read and given back after the write.
Only one task at a time can be between them. A task that wants the mutex while another has it waits, and waiting
uses no processor time. The cost is time. `race` prints each run's time, and the locked run is slower. A good
report also says why `PREEMPT_OFF` would work on this one-processor machine but is the wrong tool. It stops every
other task, the drivers too, for as long as it's held.

`chorus` shows the same problem with output, `philo` shows deadlock, and `prodcons` shows two semaphores counting
the things made and the room left. A report that explains one of them in the same way earns the top band for
comparison.

## Session 4: a private namespace

**The task.** Show that each task has a namespace of its own. Give a program a namespace that no other task sees.
Compare HydraOS's way with a Unix system's mount table, and with Plan 9's.

**Notes.** Sections 11.5 and 11.8 are the reading. Lab 7's step with `bind` is the start. The neat experiment starts
a program first, then changes the shell's namespace, and then looks at both.

**The answer.** For example:

```session
0:/> sleep 100 &
0:/> bind /sd/0/sample /mnt
0:/> ls /mnt
as/      c/       either   events/  hi       hybase/  hylang/  nsum     tick
upper
0:/> ns | tail -2
mount '#P' /grid grid
bind '#f/0/sample' /mnt
0:/> ns 3 | tail -2
bind '#P' /pc
mount '#P' /grid grid
0:/> unmount /mnt
```

`sleep`, in task 3, started with a copy of the shell's namespace. The `bind` after it changed only the shell's copy,
so task 3 doesn't have `/mnt`. To give a program a namespace of its own, change the namespace of the task that
starts it. Type `rc`, bind in rc, and run the program from there. The program gets rc's copy, and the shell's is
untouched, as section 11.5 shows. A program started with `SPAWN_NEWNS` (Appendix K) gets the standard namespace
instead of a copy.

For the comparison, a traditional Unix system has one mount table, which every process shares, and changing it
needs the administrator. Plan 9, which HydraOS follows, gives each process group a namespace of its own. It's built
with `bind` and `mount`, and any program may change it. A good report says what each choice makes easy, such as a
private `/bin`, or a test directory in place of a real one. It also says what each makes hard, such as two programs
that disagree about what a name means.

## Session 5: a filter, by the system calls alone

**The task.** Write a filter in assembly. A filter is a program that reads its standard input, changes it, and
writes its standard output. Use the system calls directly (section 31.13), not the SDK's `toollib` that the sample
`upper` uses.

**Notes.** `show.s` (section 31.14) is nearly there. It reads a file in pieces of 256 bytes. A filter reads fd 0
instead of a file it opened. Watch for the piece of exactly 256 bytes. Its count's low byte is 0, and a loop that
counts with Y must allow for that.

**The answer.** For example, `lower`, which makes capital letters small:

<!-- listing educator/samples/lower.s -->

```text
; lower - its input, in small letters: a filter, by the system calls alone
.include "hydra.inc"
.include "hyx2.inc"
.include "macros.inc"

            HYX2_PROGRAM "lower", main

.zeropage
count:      .res 2              ; The bytes in buf

.bss
buf:        .res 256            ; A piece of the input

.code
main:
@read:      LDR r0, buf         ; 256 bytes of fd 0 at most
            LDR r1, 256
            lda #0
            jsr READ
            bcs @fail
            sta count           ; The count read: .A (low), .X (high)
            stx count + 1
            ora count + 1
            beq @done           ; (0: the input's end)
            ldy #0              ; Each byte: A to Z made a to z
@byte:      lda buf,y
            cmp #'A'
            bcc @next
            cmp #'Z' + 1
            bcs @next
            ora #$20
            sta buf,y
@next:      iny
            cpy count           ; (A count is 256 at most: 0 here is 256)
            bne @byte
            LDR r0, buf         ; The piece, to fd 1
            lda count
            sta r1
            lda count + 1
            sta r1 + 1
            lda #1
            jsr WRITE
            bcs @fail
            bra @read
@done:      rts
@fail:      lda #1              ; The end, with code 1
            stz r0
            stz r0 + 1
            jmp EXITS
```

<!-- session
cd /ram
!file educator/samples/lower.s
-->

```session
/ram> as lower.s
/ram> echo Hello, World | ./lower
hello, world
/ram> head -3 /rom/README | ./lower
the hydra-16's rom disk
=======================

```

A good report compares the program with `upper.s`, in `/sd/0/sample/as`. `toollib` adds what a real tool needs:
file arguments as well as standard input, buffered output, a usage line, and error messages in the system's form.
The top band also says what happens on an error. Here the program ends with code 1, but prints no message.

## Session 6: seeing inside

**The task.** Do Lab 26, and the bug hunt of section 33.8. Then explain how `db` stops, steps and changes another
program, using only files.

**Notes.** Lab 26's answers are in Topic 14. The bug hunt's answer is in section 33.8 itself, so mark the method.
Look at where the student looked, and why.

**The answer.** Section 33.11 has it. `db` writes `stop`, `start`, `step`, `next`, `break` and `nobreak` to the
task's `/proc/N/ctl`, and reads and writes its memory through `/proc/N/mem`. A task being debugged stops at a `BRK`
instead of ending, which is how breakpoints work. So `db` has no special powers, and any program could do what it
does. A good report notices what that means for safety, after session 2. The same files would let any program
change any other.

## Session 7, if you like: the race in assembly

**The task.** Write session 3's race in assembly. Some tasks add to a shared counter, first without a lock and
then with a mutex. Show the lost adds, and their cure.

**Notes.** It's the biggest program of the course, so give it the whole session. `race.c` is the plan to follow,
call for call. The calls are in Appendix K:

- `SEG_CREATE`, `SEG_ATTACH` and `SEG_MAP` for the shared counter;
- `SEM_NEW` with `SEM_MUTEX`, `SEM_ACQUIRE` and `SEM_RELEASE` for the lock;
- `SPAWN` and `WAIT` for the workers.

The hardest part is telling each worker the segment's and the lock's numbers. The simplest way is as arguments, as
`race.c` does. Section 31.15 shows how to reach a RAM bank at $8000.

**The answer.** There's no single listing to compare with, so mark it against `race.c`. A working answer has:

1. a parent that makes the segment and the mutex, and starts two or more workers with their numbers;
2. workers that attach to the segment and map its bank, so the counter is at the same address in each;
3. a loop of read, a little work, and write, with the work long enough to show the race;
4. the same loop with `SEM_ACQUIRE` before the read and `SEM_RELEASE` after the write;
5. a parent that waits for every worker, then prints the counter, and the adds lost.

The top band explains why the count without the lock differs from run to run, and measures what the lock costs.

## The essay

**The task.** *Choose one design decision in HydraOS, find it in the source, and argue for or against it.* The essay
is two to three thousand words, with the source quoted where it matters.

**Notes.** These are good decisions to choose from:

- sixteen fixed tasks;
- bank registers on the zero page;
- control files that take text;
- per-task namespaces;
- drivers as tasks;
- one tick as the time slice;
- protection by placement, not by hardware.

Session 2 and session 3 have already given evidence for the last two.

| | 4 | 3 | 2 | 1 |
|---|---|---|---|---|
| **The claim** | A clear position, with its limits | A clear position | A description, not an argument | No position |
| **The evidence** | The source, quoted and explained; an experiment of the student's own | The source, quoted | The manual only | None |
| **The costs** | Weighs what the decision buys against what it costs, and names an alternative from a real system | Names costs and benefits | One side only | None |
| **The writing** | Plain, ordered, and short enough | Clear, with lapses | Hard to follow | Unreadable |
