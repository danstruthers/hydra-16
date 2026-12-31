# The boot

What happens from the moment the reset line goes high to the first prompt.  The code is `base/kernel/reset.s`, with
POST in `post.s` and the drivers' start in `task.s`.

## Contents

1. [The reset stub](#the-reset-stub)
2. [Step 1: every task's state](#step-1-every-tasks-state)
3. [Step 2: the console, the banner and POST](#step-2-the-console-the-banner-and-post)
4. [Step 3: the interrupts](#step-3-the-interrupts)
5. [Step 4: the boot drivers](#step-4-the-boot-drivers)
6. [Step 5: the tick, init, and the idle loop](#step-5-the-tick-init-and-the-idle-loop)
7. [HydraOS's boot script](#hydraoss-boot-script)
8. [The module directory](#the-module-directory)
9. [After the boot: the kernel's messages](#after-the-boot-the-kernels-messages)
10. [Rebooting, and the hardware test](#rebooting-and-the-hardware-test)

---

## The reset stub

When the reset line goes high, the W65C02S reads the RESET vector at `$FFFC` and jumps there.  `$FFFC` is in the
BIOS ROM's page 0, which is always at `$F000-$FFFF` ([the kernel](kernel.md#the-bios-roms-pages)), and the vector
points into page 0 too, so the reset code is there whatever `W` holds.  `W` isn't reset: it powers up random and keeps
its value through a reset ([the quirks](../02-hardware/quirks.md#registers-that-power-up-random)), so `$E000-$EFFF`
may hold any page, and W7 may have the CPU at 7.16 MHz or at 3.58 (slow mode).  Both speeds are safe for every part.

The reset stub, in page 0:

* interrupts off (`sei`), decimal mode off;
* `W` = 1: W7 clear, so the CPU runs at 7.16 MHz from here on, and `$E000-$EFFF` shows page 1, the kernel's
  resident page;
* `T` = 0 (the kernel task's RAM and stack), the stack pointer at `$FF`, then `BOOT`.

On a 1.8D board, `W` pages all of `$E000-$FFFF`, 8K at a time, so the CPU may start on any of the 16 pages: every
page has the same bytes at `$F000-$FFFF`, page 0's, so the reset stub is there on all of them.  The CPU runs at 3.58 MHz there, with no slow mode.

From here the boot runs in **task 0, the kernel task**, with interrupts off, in five steps.

---

## Step 1: every task's state

Nothing in RAM can be trusted after power-up, and the bank registers are random too.  For each task, 15 down to 0, the
boot sets `T` to the task and then, in that task's RAM:

* its bank registers `$00` and `$01` to 0;
* its OS zero page (`$80-$FF`): the task free (`ST_FREE`), no flags, no preemption hold, no notes, its saved stack
  pointer;
* its OS area: no irq entry and no serve entry, every interrupt line unowned in its copy of the owners' table, all 16
  fds closed.

It can't use the stack while it does this: changing `T` changes the stack page under it.  Then, back in task 0:

* the kernel task is made ready, and never preemptible (its `TK_PREEMPT` is 1 for ever);
* `U` = 0, and `V` = line 15's vector entry, the one `BRK` uses;
* the kernel task's tables are cleared: the parents, the tasks' banks, semaphores, exit records, CPU times, shared
  segments, the note groups (each task its own), the channel table (no open files), the device table (no devices), the
  namespaces;
* the kernel task's serve entry is set to the KCALL dispatcher, and its irq entry to the tick's handler.

---

## Step 2: the console, the banner and POST

* **The bring-up console**: the serial port, polled, at 9600 8N1 (`cons.s`).  Everything the kernel prints until a
  console driver takes the port over goes out this way, and it's also kept in the kernel's message buffer
  ([below](#after-the-boot-the-kernels-messages)).  Polled means a look at the status register before each byte (the
  W65C51N's, whose status always says its transmitter is empty, is timed instead: a character's time after each byte).
  Once a driver has the ACIA's receive interrupt on, a Rockwell build times its bytes too and leaves the status register
  alone: reading it clears the interrupt, and one that had come but not yet been taken would be lost.
* **The banner**: `Hydra-16: kernel ABI 2`.  The ABI is the version of the system calls and of what programs share
  with the kernel: a program or a module built for ABI 2 runs on any kernel that says 2, and on no other (`E_NOEXEC`).
* **POST** (`post.s`): it checks that the tasks' RAM is kept apart (the `T` lines), that the shared RAM is shared,
  the `W` lines, and every RAM bank chip's lines, and finds the modules: the 2 MB chips on the memory cards, up to 15
  (memory slot 0's card has modules 0-2 and the shared RAM; memory slots 1-3 hold 3-6, 7-10 and 11-14).  [Building
  it](../02-hardware/building.md#post-the-power-on-self-test) explains its report.  Bad RAM is recorded and left
  unused.  A `T` typed during POST starts the hardware test instead of the system.  Any other letter is kept, a capital,
  as the boot's init's argument: HydraOS's init takes an `S` ([below](#hydraoss-boot-script)).
* **The environments' banks**: each task's environment is a RAM bank of the kernel task's, from the first good module;
  they're emptied.  With no good module, there are no environments.
* `RAM modules: NN`: how many modules POST found good (`03` with memory slot 0's card alone).

---

## Step 3: the interrupts

`IRQ_INIT` (`irq.s`) writes all 16 entries of the vector RAM: each line's entry points to its stub in page 0
(`common.s`).  It sets every line's owner to nobody, then gives the **VIA's line, 0, to the kernel**: the VIA's
timer 1 is the system's tick.  The VIA's line also carries timer 2 and CA1, which the kernel passes on as lines of
their own (16 and 17) to the drivers that own them ([the kernel](kernel.md#interrupts)).

---

## Step 4: the boot drivers

`K_TASK_BOOT` (`task.s`) reads the paged ROM's **module directory** and sets up a task for each module
that's a **driver** with the flag **`HF_BOOT`**, in the directory's order: the first in **task F**, the next in **task E**,
and down.  Each is set up as `SPAWN` would set it up: its bank at `$A000`, and its first instruction the
kernel's, which copies its data into its RAM, clears its BSS and goes on to its `init` entry.  None runs yet: interrupts are still off, and the kernel task
holds the CPU.

The base's directory has two boot drivers: `ser` (task F) and `kdev` (task E).  HydraOS's has two as well: `storage` (F)
and `kdev` (E), what its boot script can't be read without; the script starts the rest
([below](#hydraoss-boot-script)).  Each prints a line as it's set up: `task F: ser`.

---

## Step 5: the tick, init, and the idle loop

* **The tick**: VIA timer 1 is set free-running at **200 interrupts a second** (`TICK_HZ`), and its interrupt enabled.
* **Interrupts on.**  From now on the scheduler runs, and the boot drivers start: each runs its `init` (registering its
  device letters, `SRV_REGISTER`, and owning its interrupt lines, `IRQ_OWN`), then waits for requests.  While a driver's
  init runs, it's busy: a request to it waits.
* **The boot waits** for every boot driver's init to end, two seconds at most.  A driver whose init fails (it returns
  C = 1) ends; the system goes on without it.  A driver whose init doesn't end, because it has work of its own to do
  between its calls, counts as started at its first `SRV_NAP` ([the kernel](kernel.md#tasks)).
* **Init**: the module the directory names as init starts in **task 1**, as a program, with an empty namespace of its
  own and no fds.  It builds both: it opens the console (fds 0, 1 and 2) and binds what the system's namespace needs.
  **Init is the system**: in the base it's `wozmon`, the monitor; in HydraOS it's `init`, which reads the namespace file,
  runs the boot script, sets the windows up and becomes the login shell (`EXEC`).
* **Init again**: the kernel starts init again, in a task of its own with a number as its argument, when it's asked
  to (`INIT_RUN`: HydraOS's consoles ask for window n's when the user makes one: 0 to 15 are the serial port's
  windows, 16 to 31 the screen's), and by itself, with `0` or `16`, when the task that console's login shell was
  `EXEC`ed in ends: a login shell that ends is started again, with no task kept waiting for that.  An init that ends
  without an `EXEC` (the base's monitor, a test) is left ended.
* **The idle loop**: task 0 becomes the idle task.  It runs only when no other task can, and then waits for an interrupt
  with `WAI`, which stops the CPU's clock until one comes.  It also takes a turn when an interrupt handler has queued
  notes to a note group for it to send.

The base reaches the monitor's prompt in under a second, most of it spent printing at 9600 baud.

---

## HydraOS's boot script

What HydraOS starts is decided by a script, **`/lib/boot`**, which its init runs with `rc` and waits for.  The ROM's
is:

```
start snd
start vid >[2]/dev/null         # (no Vera X: it can't start, and that's all right)
start cons serial               # the serial port's console (#c, and #P: /pc)
start cons screen >[2]/dev/null # the Vera X's: its screen, and the keyboard and mouse on the card (#k)
```

`start NAME [argument ...]` starts one of the ROM's drivers, in the highest free task, and waits till it's ready
([`start`](../07-tools.md)).  With a Vera X, `snd` is in task D, `vid` in C, the serial port's `cons` in B and the
screen's in A.  Without one, `vid` and the screen's `cons` can't start, and the serial port's is in C.

**[The two consoles](../04-drivers/serial.md#two-consoles-the-serial-port-and-the-screen) have a shell each.**  The
screen is the primary one: its shell starts at once, and the serial port says `press Enter for a shell` and waits for
Enter.  With no screen, or no keyboard controller on it, the serial port's shell starts at once too.

* **To change it**, put a `lib/boot` on the card in slot 0: it runs **in place of** the ROM's (`/lib` is a union, a
  card's files first).  Copy the ROM's to start from: `cp /rom/lib/boot /sd/0/lib/boot`.
* **It must end.**  Init waits for it, so what keeps running goes in the background (`&`).
* **There's no console** till it starts one.  What's said before that goes to the serial port and `/dev/kmesg`, and
  init shows it again on the console once it's there: all the kernel's messages, on the screen.
* **To have one console alone**, leave the other's line out.  With no `start cons serial` the serial port is free for
  a driver of your own (and there's no `/pc`).
* **The devices of a driver it starts** are at their letters (`#c/consctl`) for the rest of the script, and in `/dev`
  after it: init builds its namespace again then.
* **If it starts no console**, or can't be run at all, init says so and runs the ROM's; if that starts none either,
  it starts the serial port's `cons`.
* **An `S` held down** on the serial terminal through the reset makes init run the ROM's (`/rom/lib/boot`), for a card's
  script that never ends or starts the wrong things.  Taking the card out does the same.

### The settings setup keeps

After the script and the windows' set-up (`/lib/windows`), and before the shell, init runs **`/sd/0/lib/settings`** with
`rc`, if it's there: what [`setup`](../07-tools.md#the-system) kept.  It's a line for each setting that isn't as the system starts:

```
# The Hydra's settings: setup writes this, and init runs it at each boot.
echo mode 80x30 >[2]/dev/null >'#v/ctl'
echo volume 50 >[2]/dev/null >'#a/sndctl'
```

* **Lines of your own** are left alone, so this is the place for a setting `setup` hasn't got: it needs no copy of the ROM's `/lib/boot`.
  Init waits for it, so it must end too.
* **`setup` writes `settings.new`**, which then takes the old one's name.  If a power cut leaves only that, init runs it.
* **With an `S` held down** through the reset it isn't run.  The serial port is at 9600 till it is, whatever speed was kept.
* **The plan**, with what was decided and left out: [SETUP.md](../design/plans/SETUP.md).

---

## The module directory

The paged ROM's bank 0 holds the **module directory**, at `$A200` (written by `base/tools/romimg.js` from a
`rom.txt`):

* a signature, `HYMD`, and its version;
* how many modules there are (127 at most), and which is init;
* whether bank 1 holds the hardware test;
* 16 bytes for each module: its first bank, how many banks it spans, its type (program, driver, library), its flags,
  its name (10 characters at most), and its **page**: where its header is in its first bank, `$A000 + 256 * page`.

`MODINFO` reads an entry, and kdev serves the directory as files: `#m/NAME` is a module's image, which `SPAWN` reads;
`#m/bin` lists the programs, and is bound at `/bin`.

A `rom.txt` names the modules in order, and init:

```
init        wozmon
module      ser         ; (task F: the console's driver)
module      kdev        ; (task E: the kernel's devices)
module      wozmon      ; (task 1: the monitor)
```

Bank 0's first 512 bytes hold a signature line and the ROM disk's partition table (HydraOS's `/rom`); bank 1 is the
hardware test with every paged ROM bank's checksum; the modules start at bank 2.  A module of two banks or more is at
`$A000` of its first, its banks in a row.  A module of one bank is **packed**: the build links it at the page
where `romimg.js` finds room for it (in bank 0 after the directory, in the free top of another module's last bank,
or in a bank of its own), so several small ones share a bank.  The kernel reads a module's header at its page, and
sets its task's ROM bank register to its bank as for any other.  In HydraOS, `vid` shares bank 0 with the
directory, `snd` the console driver's last bank, and `init` `play`'s.

---

## After the boot: the kernel's messages

Everything the kernel prints on the bring-up console, from the banner on, is also kept: its last 4K, in the kernel
task's RAM.  The `KMESG` call reads them, and kdev serves them as `#n/kmesg`, bound at **`/dev/kmesg`** (Plan 9's name):
`cat /dev/kmesg` shows the boot's lines long after they've scrolled away.  A driver's own messages from its init go
there too.  What's written to `/dev/kmesg` is added (the `KLOG` call), and goes out of the serial port as well while no
driver has it.

---

## Rebooting, and the hardware test

`REBOOT` starts the system again, as the reset button does: it quiets the VIA's and the ACIA's interrupts (only the
button resets the chips), then jumps to the reset stub.  With `.A = REBOOT_HWTEST`, POST starts the hardware test
instead of the system, as a `T` typed during POST does: HydraOS's `hwtest` command is this, and `reboot` the other.  Every task ends where it
is; files written are on their disks already, since the disks write through.
