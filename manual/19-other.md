# Chapter 19. The Other Devices

This chapter covers the rest of the Hydra's devices. They're the I/O header and its pins, the I²C bus, the SPI
devices and the clock. Then come the kernel's own devices, which show the tasks, the environment, the shared memory
and the ROM's modules as files. One of them lets a program answer questions in a file.

> **IN THIS CHAPTER:** You'll read switches and light LEDs on the I/O header, talk to I²C and SPI chips, set the
> clock, and look at the system through the kernel's own files: the tasks, the environment, shared memory and the
> ROM's modules. **You need:** Chapter 14. For sections 19.1 to 19.4 on a real Hydra, you also need a few parts: an
> LED, some resistors and wire.

## 19.1 The I/O header, J27

J27 brings ten of the VIA's pins out to a header, for your own experiments with switches, lights, sensors and
small circuits. They're the VIA's **port A**, PA0 to PA7, and its two **handshake** lines, CA1 and CA2.

| Pin | Name | Pin | Name |
|---|---|---|---|
| 1 | Ground | 2 | +5 V |
| 3 | PA0, and the I²C bus's SCL | 4 | PA1, and the I²C bus's SDA |
| 5 | PA2 | 6 | PA3 |
| 7 | PA4 | 8 | PA5 |
| 9 | PA6 | 10 | PA7 |
| 11 | CA1 (input only) | 12 | CA2 |

Each pin is protected by J28, an SP720 chip. It stops sparks of static, and voltages beyond the supply's, from
reaching the VIA. Even so, keep everything you connect between 0 and 5 volts.

> **CAUTION:** A pin can only give out a tiny current. That's enough for another chip's input, but not enough to
> light an LED properly. To light an LED, connect it the other way round, from +5 V through a 2.2K resistor and the
> LED to the pin. Then a 0 on the pin lights it. For anything bigger, like a motor or a relay, use a transistor.

PA0 and PA1 are also the **I²C bus** (section 19.3). While a program is using the I²C bus, the two pins belong to
the bus, and `/dev/gpio`'s commands for them don't work.

## 19.2 /dev/gpio: the pins

The `kdev` driver serves the pins as `#g`, at `/dev/gpio`:

| File | What it is |
|---|---|
| `0` ... `7` | A pin. It reads as `0` or `1`. Writing `0` or `1` sets it, and makes it an output |
| `port` | All eight pins as one byte: bit *n* is pin *n*. Writing a byte sets the outputs (the inputs stay inputs) |
| `ctl` | The pins' directions, and CA1 and CA2 |
| `ca1` | A read waits for a change on CA1, then gives the number of changes so far |

Each pin is an **input**, which the Hydra reads, or an **output**, which the Hydra sets. All the pins are inputs
when the Hydra starts.

| `ctl` command | What it does |
|---|---|
| `in` *n* | Make pin *n* an input |
| `out` *n* | Make pin *n* an output |
| `ddr` *n* | Set all eight at once: bit *k* of *n* is 1 for an output, 0 for an input |
| `ca1 rise` \| `fall` | Count CA1's rises (0 to 1) or falls (1 to 0) |
| `ca2 0` \| `1` | Make CA2 an output, 0 or 1 |
| `ca2 in` | Make CA2 an input |

```session
0:/> echo out 2 >/dev/gpio/ctl
0:/> echo 1 >/dev/gpio/2
0:/> cat /dev/gpio/2
1
0:/> echo 0 >/dev/gpio/2
0:/> cat /dev/gpio/ctl
0 in 1
1 in 1
2 out 0
3 in 1
4 in 1
5 in 1
6 in 1
7 in 1
ca1 fall 0
ca2 in
```

Reading `ctl` gives a line for each pin, with its number, its direction and its level. Then comes CA1's edge and how
many it has counted, and then CA2's setting. An input with nothing connected reads 1.

**Waiting for a button.** CA1 is an input that the VIA watches for you. Connect a push button from CA1 (pin 11) to
ground (pin 1). A resistor on the board, in RN1, holds CA1 high until you press. Then each press makes CA1 fall, and a
read of `/dev/gpio/ca1` waits for the next press:

```text
0:/> cat /dev/gpio/ca1
1
```

Press <kbd>CTRL</kbd>-<kbd>C</kbd> to stop it. A button's contacts bounce when it's pressed, so one press may count
as several.

## 19.3 /dev/i2c: the I²C bus

**I²C**, said "eye-squared-see", is a way of connecting small chips with just two wires, as well as power and
ground. One wire is a clock, SCL, and the other is data, SDA. Each chip on the bus has an **address**, a number from
$08 to $77, so many chips can share the two wires. Memory chips, clocks, temperature sensors, small displays and the
Vera X's keyboard controller all use it. The Hydra's I²C bus is on J27, with SCL on pin 3 and SDA on pin 4. The
pull-up resistors are already on the board. The time chip, U22, is on the bus too, at address $6F.

`kdev` serves the bus as `#i`, at `/dev/i2c`. Its directory has `ctl`, and a file for each chip that answers, named
by its address in hex:

<!-- session --smc
-->

```session
0:/> ls /dev/i2c
42   6f   ctl
```

Here, `42` is the Vera X's keyboard controller, and `6f` is the time chip. Writing to a chip's file sends it bytes, and
reading the file reads bytes from the chip, up to 64 at a time. Many chips have **registers**, which are numbered
places inside them. With `ctl`'s `subaddress` command, the file's offset is the register to read or write.

| `ctl` command | What it does |
|---|---|
| `speed` *n* | The bus's speed, in kilohertz, from 1 to 100. The Hydra can only go about 80, or 40 in slow mode |
| `subaddress 0` | Just bytes |
| `subaddress 1` | The file's offset is a one-byte register number, sent first (most chips) |
| `subaddress 2` | A two-byte register number, high byte first (big memory chips) |
| `act` | Lights the keyboard controller's activity light for 0.3 seconds (the Hydra does it as it reads and writes an SD card). With no keyboard controller: `no such device` |

A chip that doesn't answer gives `i/o error`.

## 19.4 /dev/spi: the SPI devices

The storage driver serves the SPI bus itself as `#S`, at `/dev/spi`. It has a directory for each of the sixteen SPI
devices. Devices 0 to 7 are on the headers J18 to J25 (section 16.2), and 8 to f are on the slots' cards. Each
directory has two files:

| File | What it is |
|---|---|
| `data` | Writing sends bytes to the device, and keeps what the device sends back. Reading gets those bytes. If none are kept, a read clocks in new bytes, sending $FF, up to 256 a read |
| `ctl` | `mode 0`, where the clock rests low, or `mode 3`, where it rests high. Both send and read on the clock's rise |

Each write is one **transaction**. The device is selected, the bytes go back and forth, and the device is let go.
Only one program at a time can have a device's `data` open. And no program can, while the device is an SD card that
the storage driver is using.

> **NOTE:** Don't `cat` a `data` file. It never ends, because a read always clocks in more bytes.

## 19.5 The clock

The kernel counts **ticks**, 200 a second, and keeps the time. Three files, from `#t`, show them:

| File | What it is |
|---|---|
| `/dev/ticks` | The ticks since the Hydra started (counting up to 65,535, then from 0 again) |
| `/dev/time` | The date and time, as `2026-10-12 09:41:00`. Write one in the same form to set the clock |
| `/dev/rtc` | Whether there's a time chip: `running`, `stopped` or `none`. `stopped` means it needs setting |

The **time chip**, U22 (section 5.5), keeps the clock running on its battery while the Hydra is off. The Hydra sets
its clock from the chip as it starts, and setting `/dev/time` sets the chip too. The easy way to do that is the `date`
command (Chapter 13), as in `date 2026-10-12 09:41`. It writes `/dev/time` for you.

## 19.6 null, zero and kmesg

| File | What it is |
|---|---|
| `/dev/null` | Swallows whatever is written to it, and reads as empty |
| `/dev/zero` | Reads as zeros, for ever, and swallows writes |
| `/dev/kmesg` | The kernel's messages since the start: the boot's, and anything else the kernel has had to say (section 9.4) |

## 19.7 /env: the environment

Each task has an **environment**, a set of variables that programs can read. A task starts with a copy of its
parent's environment. That's how a shell passes settings like `$path` to the programs it runs. `#e`, at `/env`,
shows the environment of the task that's looking, with a file for each variable:

```session
0:/> ls /env
console  home     path     prog     prompt   task     window
```

`window` is the number of the window you're in, and `console` is its console's device, `#c` or `#k`. `prog` is the path
of the program that's looking, which is `/bin/ls` here. The shell gives it to each program it
starts (section 10.4). A variable is a list of words, with a zero byte after each one:

```session
0:/> cat /env/path | xd
0000000  2e 00 2f 62 69 6e 00                             ../bin.
```

Writing a file sets its variable, and making a file makes a new variable, in the writer's own environment. So a
program that sets a variable doesn't change its parent's.

## 19.8 /proc: the tasks

`#p`, at `/proc`, has a directory for each task in use, named by its number:

```session
0:/> ls /proc
0/   1/   10/  11/  12/  13/  14/  15/  2/
```

In each are these files:

| File | What it is |
|---|---|
| `status` | One line: the task's name, state, parent, processor time (in ticks) and note group |
| `ctl` | Commands for the task (below) |
| `args` | Its program's arguments |
| `cwd` | Its current directory |
| `fd` | Its current directory, then its open files, one on each line. Each line gives the file's number, how it's open (`r`, `w` or `rw`), the device, the offset and the name |
| `ns` | Its namespace, as `ns` shows it |
| `env` | Its environment |
| `regs` | The processor's registers, as they were when the task last stopped running |
| `mem` | The 64K of memory the task sees: its task RAM, and the RAM and ROM banks it has chosen |
| `ram` | Its RAM banks |
| `note` | Writing a note's name or number sends the task that note. The names are `interrupt`, `kill`, `hangup` and `alarm` |

```session
0:/> cat /proc/1/status
forth call - 36 1
0:/> cat /proc/1/fd
/sd/0
0 rw #c 95 #c/cons
1 rw #c 95 #c/cons
2 rw #c 95 #c/cons
3 r #p 0 /proc/1/fd
0:/> cat /proc/1/regs
PC=CEE3 A=E7 X=F4 Y=FE S=D5 P=8C W=04 U=CE RAM=00 ROM=20
```

| `ctl` command | What it does |
|---|---|
| `kill` | End the task (as `kill`) |
| `interrupt` | Interrupt it (as <kbd>CTRL</kbd>-<kbd>C</kbd>) |
| `note` *n* | Send it note *n* |
| `stop` | Stop it: it isn't given any more turns until it's started again |
| `start` | Start it again |
| `step`, `next`, `break`, `nobreak` | For the debugger, `db` (Chapter 33) |

`cat` ran in task 1, HyForth's own (section 9.5), so it was looking at itself. Task 1 was in the `call` state,
because `cat` was asking `/proc`'s driver for the file. The file on fd 3 is the one `cat` had open. The registers
are the task's as it stopped to wait for the driver, in the middle of `cat`'s request. That's in the kernel, as
`W=04` shows.

`ps` and `top` read `/proc`. So does the debugger, which reads and writes a program's memory through `mem`.

## 19.9 /dev/seg: shared memory segments

The shared RAM can be divided into **segments**, pieces that several tasks can use together. A program makes one
with a system call, and gets its number. `#s`, at `/dev/seg`, lets a segment have a **name**, so other programs can
find it. It also keeps the segment alive as long as it's named.

| `ctl` command | What it does |
|---|---|
| `name` *name n* | Give segment *n* a name |
| `free` *name* | Take the name away |

Each name is a file. It reads as the segment's number and its size in 8K banks:

```session
0:/> echo name disk-s 15 >/dev/seg/ctl
0:/> ls /dev/seg
ctl     disk-s
0:/> cat /dev/seg/disk-s
15 64
```

Segment 15 is the shared RAM disk, 64 banks or 512K.

## 19.10 /dev/mod: the ROM's modules

`#m`, at `/dev/mod`, has a file for each module in the paged ROM, which holds the module's program. It also has a
directory, `bin`, of the modules that are programs, and the namespace adds that to `/bin`. `mods` lists the modules
in more detail (Chapter 13).

## 19.11 /dev/ask: files that a program answers

The files so far come from drivers, or from a disk. The files of `#q`, at `/dev/ask`, come from ordinary programs. When
you read one, HydraOS asks the program that made it, waits for the answer, and gives you that. So a program can offer
the time in words, or the score of a game, to every other program that can read a file.

| File | What it is |
|---|---|
| `new` | For the program that answers. It opens this to read and write, writes a name, and the file of that name is there. Then it reads each question from it, and writes the answer |
| *name* | For everyone else. Reading it asks an empty question, and gives the answer |

To ask a question that isn't empty, open the file to read and write, write the question, go back to the start of the
file, and read. Until a program makes a file, there's only `new`:

```session
0:/> ls /dev/ask
new
```

The easy way to make one is in hylang, with `answer`: section 24.10 has an example. There can be 8 such files at once.
A name can have 15 characters, and a question or an answer 8K. The file goes when its program ends, and whoever was
still waiting for an answer gets the error `broken pipe`.

## 19.12 Pipes, and raw memory

`#|` makes **pipes**. Each time it's opened, it makes a new pipe, 512 bytes long, whose two ends are two files.
What's written to one end can be read from the other. The shell makes one for each `|` in a command line. There can
be 8 pipes at once.

`#r` is the whole of the Hydra's RAM, and only init uses it. Its file `task` is the 32K of all sixteen tasks, one
after another, and `shared` is the shared RAM. `#r` isn't in the namespace.
