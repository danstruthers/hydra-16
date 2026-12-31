# Chapter 14. How Drivers Work

Every device on the Hydra is looked after by a **driver**. A driver is a program that knows how to talk to the
device's chips. Other programs never touch the chips themselves. Instead, the driver makes the device look like a
few files, and programs read and write those. This chapter explains how that works, and how to use any device from
the shell.

> **IN THIS CHAPTER:** You'll learn how a driver turns a device into files, how to command any device by writing to
> its control file, what the `#` device names mean, and what happens when a device is busy. **You need:** Chapter 8,
> and section 11.4.

## 14.1 Devices are files

Think about what a program wants from the serial port. It wants to send some bytes, and to receive some. That's
exactly what it wants from a file on a disk, too: to write some bytes, and to read some. So HydraOS makes them the
same. The serial port is the file `/dev/ser`, the sound chip is `/dev/snd`, and the clock is `/dev/time`.

To use a device, a program opens its file and reads or writes it. It makes the same few **system calls**, or
requests to HydraOS, that it makes for every file:

| Call | What it does |
|---|---|
| `OPEN` | Open a file by its name, for reading, writing or both. It gives back a **file descriptor**, a small number for the open file |
| `READ`, `WRITE` | Read or write bytes |
| `SEEK` | Move to a place in the file |
| `CLOSE` | Say you've finished with the file |
| `CREATE`, `REMOVE` | Make a new file, or remove one |
| `STAT`, `WSTAT` | Read a file's details, such as its name, length and time, or change them |

The idea comes from the Plan 9 operating system, and from Unix before it. It makes every device easy to use from
any language. You can even use a device from the shell, with nothing but `cat` and `echo`:

```session
0:/> cat /dev/time
2026-10-12 09:41:21
```

## 14.2 Drivers are servers

Each driver runs in a task of its own. They're in tasks F, E, D and C, and with a Vera X, in B and A too. A driver
is a **file server**. It waits for **requests**, and answers them.

Say a program calls `READ` on a device's file. The kernel turns the call into a request, such as "read 100 bytes of
file 3, from offset 0", and hands it to the driver's task. The driver does the work, perhaps waiting for the device,
and gives back the bytes. The kernel copies them into the program's memory, and the program carries on.

<figure>
<img src="figures/server.svg" alt="A program calls READ; the kernel passes a request to the driver's task; the driver talks to the chip and replies">
<figcaption>Figure 14-1. A program reads a device's file.</figcaption>
</figure>

A driver can even run twice. With a Vera X there are two `cons` drivers, one for the serial port and one for the
screen. Each is in its own task, with its own memory, so nothing you type at one can turn up at the other.

A driver is just a program that serves files. So it doesn't have to be in the ROM, or start when the Hydra starts.
The PC tool, which serves `/pc`, is a program on your PC.

A small job doesn't need a driver, or a task, of its own. The Hydra has only sixteen tasks, so one driver often
does several jobs. For example, `kdev` serves the kernel's devices and the I/O header's pins. Between those
requests, it looks at a Vera X's keyboard and mouse.

> **HOW IT WORKS:** A driver also owns its device's **interrupt line**. The device uses it when it needs attention,
> perhaps because a byte has arrived or a timer has run out. Then the kernel runs the driver's **interrupt entry**.
> That's a few instructions that collect the byte or note the event, then tell the tasks that were waiting for it.
> So a program can wait for a key without using the processor at all.

## 14.3 Device names

Each driver gives its files a **device name**. A device name is a `#` and a letter, and sometimes a **spec** after
them, which chooses one of the driver's devices. You can use a device name anywhere you'd use a path:

```session
0:/> ls '#t'
rtc    ticks  time
0:/> cat '#fx/lib/shell'
/bin/forth -l
```

In rc, `#` starts a comment, so device names must be in quotes. `#fx` is HydraFS's disk `x`, the ROM disk.

You'll rarely need device names, though. The namespace (Chapter 11) puts every device at a friendlier path. For
example, `#t` is bound at `/dev`, so its `time` file is `/dev/time`.

| Device | Driver | Usually at | Chapter |
|---|---|---|---|
| `#c` | cons | `/dev`: `cons`, `consctl`, `wctl` ... (the serial port's console) | 15 |
| `#k` | cons | `/dev`, for a shell on a Vera X's screen: the same files | 18 |
| `#P` | cons | `/pc`, `/grid` | 11, 15, 28 |
| `#S` | storage | `/dev/spi` | 16, 19 |
| `#d` | storage | `/dev/sd` | 16 |
| `#f` | storage | `/sd`, `/rom`, `/ram`, `/sram` | 16 |
| `#a` | snd | `/dev`: `snd`, `sndctl`, `psg`, `zsm`, `bell` | 17 |
| `#v` | vid | `/dev/vid` | 18 |
| `#g` | kdev | `/dev/gpio` | 19 |
| `#i` | kdev | `/dev/i2c` | 19 |
| `#/` | kdev | `/` | 11 |
| `#n` | kdev | `/dev`: `null`, `zero`, `kmesg` | 19 |
| `#t` | kdev | `/dev`: `ticks`, `time`, `rtc` | 19 |
| `#m` | kdev | `/dev/mod` | 19 |
| `#s` | kdev | `/dev/seg` | 19 |
| `#q` | kdev | `/dev/ask` | 19 |
| `#e` | kdev | `/env` | 19 |
| `#p` | kdev | `/proc` | 19 |
| `#|` | kdev | (pipes: made by the shell's `|`) | 19 |
| `#r` | kdev | (the whole RAM, for init alone) | 19 |

## 14.4 Control files

Most devices have a **control file**. It's usually called `ctl`, but the console's is `consctl` and the sound
driver's is `sndctl`. A control file works in two directions:

* **Write a command to it**, as a line of text, to tell the driver to do something or change a setting.
* **Read it**, to see the driver's settings, as lines of text.

For example, the serial port's control file sets the port's speed and its flow control. Reading it shows those two
settings, then two lines of counts that help with a line that's giving trouble (section 15.6):

```session
0:/> cat /dev/serctl
b9600
x1
pc 0 req, 0 cut short, 0 unanswered, 0 damaged, 0 nak, 0 gone
line 0 overruns, 0 framing errors, 0 dropped
```

Typing `echo b115200 >/dev/serctl` would change the speed. Because commands are plain text, any program can send
them. You can try them out at the shell before you use them in a program. If the driver doesn't understand a
command, you get the error `invalid argument`:

```session
0:/> echo fly >/dev/gpio/ctl
echo: write error: invalid argument
```

The following chapters list every command each control file understands.

## 14.5 When it goes wrong

Every system call either succeeds or fails. When it fails, it gives an **error code**, a number from 1 to 255 that
says what went wrong. Programs print the code's message, like `not found` or `busy`. Appendix G lists them all. The
ones you'll see most from devices are:

| Message | Means |
|---|---|
| `invalid argument` | The driver didn't understand the command, or a number was out of range |
| `busy` | Someone else is using the device, the channel or the file |
| `no such device` | The device isn't there: no Vera X, no SD card ... |
| `not allowed` | That file can't be read, or can't be written |
| `i/o error` | The device didn't answer, or answered wrongly |
| `not yet: try again` | Nothing is ready yet, and the program asked not to wait |

## 14.6 Claims

Some devices can only do one thing at a time, so a program can **claim** them. It can claim the sound driver's
channels, the Vera X's chip or an SPI device, for example. While a program has a claim, the driver refuses other
programs' requests with `busy`. The sound driver says `busy` to the commands written to `sndctl`, but it quietly
ignores what's written to its other files. The claim ends when the program releases it, or when it closes the device's
files. That happens anyway when the program ends, so a program that crashes can never leave a device stuck.
