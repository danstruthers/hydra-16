# Lab 26. Taking Programs Apart

> **THIS LAB:** One lesson, and a second for the extra steps, after Lab 25. Manual: Chapter 31, sections 31.1 to 31.3;
> and Chapter 32, sections 32.1 to 32.7. You need a Hydra, and `stars.s` from Lab 25. If it isn't in `/ram`, copy it
> back from your own directory, with `cp /sd/0/bob/stars.s /ram` and your name. Work in `/ram`, so type `cd /ram`
> first.

<p class="fields">Name <span></span> Team <span class="short"></span> Date <span class="short"></span> My first job <span class="short"></span></p>

> **YOUR TEAM:** **A pair at each seat.** In step 5, one of you types `s`. Before each one, the other says what PC
> and A will be. Swap after every two steps. The debugger is the seat's own, so the other pair's `stars` runs on.

> **BY THE END** of this lab, you can:
>
> * take a program apart with the disassembler, with and without its labels;
> * run a program in the debugger, an instruction at a time, and read its registers.
>
> **Words to know:** A **disassembler** turns a program's bytes back into assembly language. A **debugger** runs a
> program under your control, so that you can stop it and look inside. The program counter, or **PC**, holds the
> address of the next instruction.

### Do: the disassembler

1. Assemble `stars.s` with a labels file, and take the program apart again:

```text
/ram> as -l stars.s
/ram> dis stars
/ram> dis -l stars.lbl stars
```

   ✎ What's the difference between the two listings? What has `dis` no way of getting back from the program?

<div class="write l3"></div>

2. Put it back together, and compare:

```text
/ram> dis stars >stars2.s
/ram> as stars2.s stars2
/ram> cmp stars stars2 && echo the same
```

   ✎ Before you type the last line, guess: will `stars2` be the same as `stars`, byte for byte? Then type it. What
   did `cmp` say? What does that prove?

<div class="write l2"></div>

3. Now look inside a program you didn't write. Type `dis /rom/bin/echo | more`. ✎ Find one system call that
   `echo` makes. Which is it?

<div class="write"></div>

### Do: the debugger

4. Start `stars` in the debugger, and load the names:

```text
/ram> db ./stars
db> l /lib/as/hydra.inc
db> l stars.lbl
db> d main 9
```

   ✎ Copy the first line `db` printed when it started. What's in PC, and in A?

<div class="write l2"></div>

5. Step through the program an instruction at a time. After each `s`, write what changed.

| I typed | PC | A | The next instruction | What just happened |
|---|---|---|---|---|
| `s` | | | | |
| `s` | | | | |
| `s` | | | | |
| `s` | | | | |
| `s` | | | | |

> **EXTRA STEPS:** That's the core of this lab. Now go on to the Questions, and leave out any marked **Extra**.
> The steps below are for a second lesson, if you have one. In it, first check `/ram`. If it has lost `stars.s`,
> copy it back and assemble it again, as in step 1. Start `db` and load the names as in step 4, type `s` twice, and
> then start at step 6.

6. Look at the program's variables with `m row 2`. ✎ What's in `row`? What's in `count`, and why?

<div class="write"></div>

7. Let it run to a breakpoint. Set one where the program is about to print a new line, and continue. That place
   is `line+B`, which means $B bytes on from the label `line`:

```text
db> b line+B
db> c
db> r
db> c
db> c
```

   ✎ What does the program print between each stop? What does `r` show, each time?

<div class="write l3"></div>

8. Change the program while it's stopped. The instruction `lda #$2A` loads the star. Find its address with
   `d line 3`, and write the code of a different character over the `2A`. For example, if the `A9 2A` is at $0844,
   the `2A` is at $0845. Then type `x` to clear the breakpoint, so that `c` runs the program to its end:

```text
db> w 0845 23
db> x
db> c
```

   ✎ What does the program print now? Is `stars.s` changed? Is the file `stars`?

<div class="write l2"></div>

9. If the program ran to its end, `db` has finished too. If it's still stopped, leave the debugger with `q`.

### Questions

1. ✎ **Alone.** What's a disassembler for, if you already have an assembler?

<div class="write l2"></div>

2. ✎ `dis` can't always tell code from data. Why not? What does it do about a byte that isn't an instruction?

<div class="write l2"></div>

3. ✎ **Alone.** What's the difference between `s` and `n` when the next instruction is a `jsr`?

<div class="write l2"></div>

4. ✎ **Extra.** What is a breakpoint? How does `db` make the program stop there? Section 32.11 tells you.

<div class="write l2"></div>

5. ✎ **Extra.** You find a bug with the debugger, and fix it by writing into memory. What must you still do?

<div class="write"></div>

> **BEFORE YOU GO:** You've seen the same program as its source, as `dis`'s assembly, as bytes, and running. Which
> one *is* the program? Why?

<div class="write l2"></div>

<div class="keep">

### Check yourself

| ☐ | I can | Step |
|---|---|---|
| ☐ | disassemble a program, with and without its labels | 1 |
| ☐ | assemble a disassembly, and show that it's the same program | 2 |
| ☐ | find a system call in a program I didn't write | 3 |
| ☐ | start a program in the debugger, and read the line of registers | 4 |
| ☐ | step through a program, an instruction at a time | 5 |
| | **Extra steps** | |
| ☐ | look at a program's variables in memory | 6 |
| ☐ | set a breakpoint, and continue to it | 7 |
| ☐ | change a stopped program's memory, and leave the debugger | 8, 9 |

> **CHALLENGE:** ★ Section 32.8 hunts a real bug in `show1`. Section 32.12 shows how to make `show1.s` from
> `show.s` in Chapter 30. Make it, and run `./show1 nothing`. Then find the bug yourself with `db`, *before* you
> read how the manual found it.

</div>
