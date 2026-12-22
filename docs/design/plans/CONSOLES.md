## **Two consoles, and a boot script**

*A plan* (December 2026), *done*: `DRIVER_START` and `start`, the boot script, the two consoles, and the books; tried on the board, and it works.  What follows is as it was
planned: before this work one driver, `cons`, was the serial port, the windows and
the Vera X's screen at once: both terminals showed the same window, and the PC's keys and the Vera X's keyboard's went to
the same place.  This makes them two consoles, each in a task of its own, sharing nothing; and what's started at boot
is decided by a script the user can change.  The serial port is then free for other work, a network link say, on a
system whose console is the Vera X's.

### **What was decided**

The user's choices:

* **Two consoles, two tasks.**  The Vera X's console has the screen, its keyboard and its mouse; the serial console
  has the serial port.  No keystroke of one reaches the other.
* **A boot script decides what's started**, and the user can change it.  The default starts a Vera X console, if
  there's a Vera X, and a serial console.  How long the boot takes doesn't matter.
* **The Vera X's console is the primary one** when both are there.
* **The serial port can be a network adapter** instead, when there's no other and it's set up that way.
* Early messages: the serial port is better than nothing ([below](#early-messages) for the screen too).

Mirroring goes: `consctl`'s `both`, `screen`, `serial` and `seats`, one window on both terminals, and one cut buffer
for both.

### **What starts, and in what order**

1. **The kernel** starts the drivers the script can't be read without: `storage` and `kdev`.  Only they keep
   `HF_BOOT`; `cons`, `snd` and `vid` lose it.
2. **init** starts the RAM disks, builds the namespace (`/lib/namespace`), runs the boot script with `rc`, waits for
   it, and ends.  It no longer becomes a shell (from step 3: with the one console of step 2 it still does).
3. **The script** starts everything else.

```
# /rom/lib/boot: what the system starts (a sketch)
start snd
if(start vid) start cons screen     # (vid ends in its init with no Vera X: start fails)
start cons serial
```

* **`start NAME [argument ...]`** is a new command: a driver of the paged ROM's started in a task of its own, the
  highest free, and waited for till its init is done (two seconds at most, as the boot waits today).  It fails, with a
  message, if there's no such driver, no task free, or the driver ends in its init.
* It needs **a new system call**: `DRIVER_START`, as `SPAWN` refuses a driver (and its flags are all taken).
  The driver gets the arguments at `r0` as its init starts; the boot's drivers have none.
* A second `start cons serial` must fail: its device letter is taken (`snd` started twice: `already exists`).

### **The user's script**

`/lib/boot` is found as `/lib/shell` is, through `/lib`'s union: **a card's `/lib/boot` is used in place of the
ROM's**, not after it (both would start things twice).

* Changing it needs a card in slot 0 (or a new ROM): the RAM disks are empty at power-up.
* **A bad script can't lock the user out.**  If no console is running when the script ends, init starts one: the
  Vera X's if there's one, and the serial one.
* **An `S` held on the serial terminal at power-up** uses the ROM's script, for a card's script that starts the wrong
  things.  It has to be the serial terminal's: nothing reads the Vera X's keyboard yet then.  With no terminal, take
  the card out.

### **The two consoles**

One module, `cons`, run twice.  A driver's state is all in its own task's RAM and banks, so the second copy has its own
windows, keys, scrollback, cut buffer and note groups with no new code for it.  Its argument says which it is:

| | `cons serial` | `cons screen` |
| :-- | :-- | :-- |
| Device | `#c`, as now | a letter of its own (`#k`, free today) |
| Keys | the ACIA's | `kbin`'s: `kdev` writes the Vera X's keyboard and mouse to `#k/kbin` |
| Output | the serial port | `#v/term` |
| Only its own | `ser`, `serctl`, `ser9p`, `#P` (`/pc`), the ACIA and timer 2 | |
| Size | the terminal's, asked for and reported | the screen's, from `#v/ctl` |

`#c` stays the serial console's, as `ser`, `ser9p` and the PC tool go with it.  Being primary isn't about the letter.

**Primary** means:

* its shell starts at once; the serial console's doesn't, when the Vera X's is there with a keyboard;
* it's started first, and init's messages and the script's go to it as soon as it's up;
* a program that wants *the* console finds the primary one.

**Shells.**  Each console asks for its own, with `INIT_RUN`, as `cons` does today for a new window (Ctrl-] c); and
again when window 0's shell ends, once a second at most.  So the kernel no longer watches the task the boot's init was
in.  The Vera X's asks as it starts.  The serial one, with a Vera X and its keyboard there, waits: it says `press Enter`, and asks
when Enter comes.  With no Vera X, or one with no keyboard (the user's choice), it asks with no Enter.

**Is there a keyboard?**  `kdev` knows, but not at once: it looks for the input controller from half a second into the
boot, a second apart, as one can be slow to start.  `kdev` opens `#k/kbin` only when it has found it, so the Vera X's
console can say so in its `consctl` (`keyboard yes`), and the boot script's last line needs no option: the serial
console looks there till `kdev` would have given up, then starts its shell if there's still none.  Enter starts it
sooner.  What's found is the controller, and that's taken as a keyboard: using the Vera X's shell needs one
plugged in, and nothing is done about one that isn't (the user's choice).  Enter on the serial terminal still gets a
shell there.

**Frames.**  `/pc`'s and 9P's frames don't start a shell, so the PC tool can
serve files with nobody at the terminal.

**Which console.**  `INIT_RUN`'s argument is a window number, 0 to 15, today.  It gets the console too, both consoles
having a window 0; init opens that console's window, and sets **`$console`** (`#c` or `#k`) beside `$window`.  What
binds `'#c'$window` at `/dev` uses `$console` then: rc's profile, HyForth's, hylang's, BASIC's shell library, `newwin`
and HyForth's `send`.  A program using `/dev/cons` and `/dev/consctl` needs no change.

### **Early messages**

Till a console starts, the kernel's messages go out of the serial port, by its own polled routine, as now.  The kernel
also keeps the last 4K of them (`/dev/kmesg`).  So **the Vera X's console writes `/dev/kmesg` to its first window as it
starts**: the screen shows the whole boot, a moment late, and nothing is lost with no serial terminal connected.  A
boot that stops before then is still seen only on the serial port.

### **The keyboard's start**

`kdev` opens the console's `kbin` half a second into the boot, and gives the keyboard up if it isn't there.  The console
may come later now, or never, so `kdev` tries again at each look till it opens.  A driver mustn't wait on another that
may be waiting on it: `kdev` only opens and writes `#k/kbin`, and `cons screen` calls `kdev` for nothing while it
serves.  Reading `/dev/kmesg` (`kdev`'s) as it starts is the one place to watch.

### **The serial port as a network link**

Not part of this work, but what it must leave room for:

* `start net serial` in the boot script, in place of `start cons serial`.  A script can start it only when there's no
  network card.
* It's another driver, which owns the ACIA alone.  It gives packets as a file, read and written whole, and a `ctl`, as
  a network card's driver would: what's above doesn't know which it has.
* The ACIA's code (the rings, the paced sending, the frames) is kept apart from the windows' in this work, so the link
  can use it.

### **What it costs**

* **Tasks.**  With a Vera X, eight standing at its shell's prompt (seven today), and nine once the serial shell is
  started: eight or seven free.  Without one, six, as now.
* **The kernel.**  Page 1, where the boot and the task calls are, has 420 bytes free after step 2 (462 after step 1, 511 before); page 0, 686.  The watch
  on init's task stayed, one for each console.
* **`cons`'s banks.**  Its first bank is all but full (28 bytes), its second has 700 bytes, its third 13K.  Taking the
  seats out gives some back, and new code goes in the third.
* **RAM.**  The second console takes banks of its own for its windows.
* **Task numbers move.**  `cons` isn't in task F any more.  The boot tests and the books say it is.

### **The steps**

Each with its tests first, and the whole suite green before the next.

1. **Starting a driver** (built): the call and `start`.  Tests: a driver started after boot, with arguments; each way it
   fails.
2. **The boot script** (built): init runs `/lib/boot`; the kernel starts `storage` and `kdev` alone; the fallback (the
   ROM's script, then `cons` alone) and the key; `/dev/kmesg` written (`KLOG`), so what's said before there's a console
   is kept and shown on it.  One console still, mirrored as today, so a fault here isn't the split's.  Tests:
   the ROM's script, a card's, one that fails, one that starts nothing.
3. **The split** (built: what differs from the plan is below): consoles ask for their own shells; `cons serial` and `cons screen`; `#k`; `$console`; `kdev`; the kernel's messages on the screen;
   mirroring and seats taken out.  Tests: keys to each and never to the other, Ctrl-C in each, no Vera X, a Vera X and
   no keyboard (the serial shell starts by itself), `/pc` and 9P with the serial shell not started.
   As built: the kernel still starts a console's shell again when it ends, one watch for each console (`INIT_RUN` takes
   0-31: from 16 on, the screen's windows).  A console that watched its window for its last close would be kept waiting
   by a job left in the background there.  The boot's init asks for the screen's shell (16), then becomes the serial
   port's, or, with a screen and a keyboard, writes `wait` to `#c/consctl` and ends: `cons` asks for that shell at
   Enter.  The screen's console is shown the kernel's messages by init, not by `cons`.  On the screen `/dev` has
   `#k`'s files ahead of `#c`'s, so `/dev/ser` is still the serial port.  `kdev` no longer waits for the console: the
   mouse and the activity light work with none, and the keys go to it once there is one.
4. **The books** (done): the boot, the drivers, the consoles, video; the four books, their listings all replayed and their pictures
   of the screen taken again.  Drawing from the serial terminal needs `text off`, now that the screen has text of its own.
5. **On the board** (done, December 2026): it works.  Planned with the Rockwell and the WDC ACIA; tried on the user's board, with
   the one it has.

Later: `net serial`.

Dingus Quest Zero is left out of this work (the user's choice).  It takes the screen alone only when `consctl` says
`terminal both`; no console will say so any more, so it should play as it is, at its own console's size.  Its tests that
set the mirrored terminals up are skipped, and said to be, till it's taken up again.

### **Still open**

* The `start` call takes drivers from the paged ROM alone.  Drivers from a card would let the script load a new one
  with no ROM burned; they'd need a loader for the driver kind.
