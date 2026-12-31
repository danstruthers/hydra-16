# 4. The drivers

A **driver** is a module of the paged ROM that serves a device as files, in a task of its own.  This chapter is each of
them, from the serial port, which everything else depends on, to the Vera X: what files each serves, what you can do
with them from the shell, and how each works inside.  [Chapter 3](../03-base/files.md) explained the file model they
all follow; [servers and drivers](../09-programming/servers.md) is how to write one.

## Contents

1. [The consoles](serial.md): `ser` (the base's) and `cons` (HydraOS's): the serial port's console and the screen's,
   the line editor and raw mode, the windows, the serial port, `/pc`.
2. [The kernel's devices](kdev.md): `kdev`: the modules, `/proc`, pipes, the environment, shared segments' names, the
   clock; and in HydraOS, in the same task, GPIO, I2C and the Vera X's keyboard and mouse.
3. [Storage](storage.md): `storage`: the SPI bus, SD cards, the RAM disks, the ROM disk, and HydraFS.
4. [Sound](sound.md): `snd`: the YM2151 and the Vera X's PSG as one synthesizer, and the PCM.
5. [GPIO, I2C and SPI](gpio.md): the VIA's port A, its pins, the I2C bus (`kdev`'s); the SPI devices as files.
6. [Video](video.md): `vid`: the Vera X's screen, its files, drawing, claiming the chip; and the keyboard and
   the mouse.
7. [HyBase](hybase.md): `hybase`: databases as folders and files.

## The drivers at boot

The boot starts each boot driver in a task of its own, from task F down, in the order of the paged ROM's module
directory ([the boot](../03-base/boot.md#step-4-the-boot-drivers)).  In HydraOS those are `storage` and `kdev`, and [the
boot script](../03-base/boot.md#hydraoss-boot-script) starts the rest; these are the ROM's script's tasks, with a Vera X
(without one, there's one `cons`, in C):

| Task | Base | HydraOS | Devices | Bound at |
| :--- | :--- | :------ | :------ | :------- |
| F | | `storage` | `#S` SPI, `#d` disks, `#f` HydraFS | `/dev/spi`, `/dev/sd`, `/sd`, `/rom`, `/ram`, `/sram` |
| E | `kdev` | `kdev` | `#/`, `#n`, `#t`, `#m`, `#p`, `#\|`, `#e`, `#s`, `#r`; `#g` GPIO, `#i` I2C, `#q` questions | `/`, `/dev`, `/proc`, `/env`, `/dev/mod`, `/dev/seg`, `/dev/gpio`, `/dev/i2c`, `/dev/ask` |
| D | | `snd` | `#a` sound | `/dev` |
| C | | `vid` | `#v` the Vera X (none without a card: it ends) | `/dev/vid` |
| F, B | `ser` (F) | `cons serial` (B) | `#c` the serial port's console (and `#P`, `/pc` and `/grid`, in HydraOS) | `/dev`, `/pc`, `/grid` |
| A | | `cons screen` | `#k` the Vera X's console (none without a card: it ends) | `/dev`, for a shell on the screen |

**Few tasks are kept standing.**  There are only sixteen, so what can share a task does: GPIO and I2C are in `kdev`
(HydraOS's `kdev` is the base's with them added: `hydra-os/modules/kdev`), and so is the Vera X's keyboard and mouse,
which `kdev` looks at between its calls (`SRV_NAP`), where once a program, `input`, did.  `init` doesn't stay either:
it becomes the shell.

One more is started only when it's wanted, `start hybase` (or `hybase FILE`, which does it): `#h`, [databases](hybase.md), at `/db`.

`ps` shows them (the tasks in decimal; this is the emulator without a Vera X, so `vid` and the screen's `cons` have ended):

```
0:/> ps
task  state   parent     cpu group  name
   0  ready   -          2.0     0  kernel
   1  ready   -          0.5     1  forth
  12  event   -          0.4    12  cons
  13  idle    -          0.0    13  snd
  14  idle    -          0.2    14  kdev
  15  idle    -          2.0    15  storage
```

## How a driver works

Every driver has the same shape ([servers and drivers](../09-programming/servers.md)):

* **`init`** runs once as it starts: it registers its device letters (`SRV_REGISTER`), owns its interrupt lines
  (`IRQ_OWN`), and sets its hardware up.  A driver with work of its own between its calls doesn't return from it,
  but waits in `SRV_NAP` between its turns ([the kernel](../03-base/kernel.md#tasks)): `cons` is shown as `event`
  for that, and `kdev` as `sleep` when there's a Vera X keyboard to look at.
* **`serve`** runs for each request a client makes, in the driver's own task.  Nearly every driver uses srvlib's, with a
  table of its files and a routine for each.  A driver **never waits**: when it can't answer yet it says so
  (`E_AGAIN`), and adds to its event count when things change ([waiting](../03-base/files.md#waiting)).
* **`irq`** runs for its interrupt lines, in its own task, with interrupts off and about 108 cycles to spend (the path to
  it and back takes about 92 of the 200 that interrupts may be held off).  `NOTE_QUEUE` returns `.A = 0`, an entry's
  answer, so an entry that sends a note may end `jmp NOTE_QUEUE`.
* Its state is in its own RAM and banks, so one driver can run twice, as `cons` does, its argument saying which device
  to serve; and nothing else touches its hardware.  **One driver owns each piece of hardware**:
  the serial port is the serial console's, the SPI bus and every disk the storage driver's, the YM2151 the sound
  driver's, port A `kdev`'s (its GPIO and I2C), the VERA the video driver's.  That's why there are no locks: two requests never
  meet on a chip.

**Drivers rarely call each other**, and only in one direction, so none can wait on another: `kdev` writes the Vera
X's keys to the screen's console (`#k/kbin`) and its mouse to the video driver (`#v/mousein`); a console rings the
sound driver's bell (`#a/bell`), and the screen's writes the screen (`#v/term`); and the sound driver writes the PSG's registers through
the video driver (`#v/psg`).  `vid` calls nobody, and nobody calls `kdev` while serving.
