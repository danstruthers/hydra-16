# The base's C SDK

Programs in C for any system on the base, with cc65: the start-up, the link, and a C library over the kernel's calls.
[Programs in C](../../../docs/09-programming/c.md) is the guide to writing them; what it says of files, tasks, notes, the
time, RAM banks and bank programs is this.  HydraOS adds to it, in `hydra-os/sdk/c`: sound, the Vera X's screen, the
console's windows, `conio.h`, `system`, dice, and the Hydra's numbers.

```
node build.js prog path/to/hello          # In base/: path/to/hello/hello.hyx, from its .c files (and .s, if it has any)
```

| File | What it is |
| :--- | :--------- |
| `include/hydra.h` | The one to include: here, just `hydrabase.h`.  A system with more to say has a `hydra.h` of its own, which includes it too (HydraOS's) |
| `include/hydrabase.h` | The Hydra's own calls (tasks and exit statuses, the namespace, the tick, semaphores, shared segments, RAM banks, any call by `hy_call`), and what cc65's headers leave to a target: `setenv`, `fstat`, `isatty` ... |
| `include/hydracalls.h` | Every system call's address, error code and constant, each with `HY_` before its name.  Made from `base/spec/` by the build, and kept in Git: never edit it |
| `include/bankprog.h` | A program's own bank programs, its children |
| `hydra.cfg` | A program's link: the header, code and data from `$0800`, the BSS, the heap, and the C stack (2K) down from `$7F00` |
| `child.cfg` | A bank program's link (an o65 module at `$8000`) |
| `lib/` | The library's sources: the start and the end (`crt0.s`, `mainargs.s`), files and buffered stdio (`fileio.s`, `open.s`, `fopen.s`, `hyfile.h` ...), `printf` (`printf.inc`), directories, errors, the environment, `signal`, the time, and `hydrabase.h`'s calls, split by call so that a program links only those it makes |
| `clib/` | For a system with its C library in the paged ROM: the library's start there and its bank's link, and the start of a program that uses it (`crt0.s`).  The system's own list, `clib.def`, says what goes in, and `base/tools/romlib.js` makes it (HydraOS's: [the plan](../../../docs/design/plans/CLIB.md)).  The base alone has none |

## The library

The build makes it, `obj/sdk/c/hydra.lib`: cc65's own library for its target `none` (`printf`, `scanf`, `malloc`, the string
functions, the runtime), with the modules of `lib/` added.  One named as one of cc65's takes its place.

A system's own headers and modules go on top in the same way.  Its build asks the base's for a C target with its places
(`cTarget`: `base/build.js`, `base/tools/ctarget.js`), and its modules can take the place of the base's or cc65's.
HydraOS's `printf` is one: it's the base's (`lib/printf.inc`), and writes the Hydra's numbers too (`%N`, `%{x}d`).  Here
there are none of those, and, as in cc65 anywhere, no floating point.

The base's `printf` is cc65's, with an integer's zeros put right: `%05d` of -42 is `-0042` (cc65 has `00-42`), a
precision gives at least so many digits, `-` wins over `0`, and the flags come in any order.  `%#x` of 0 is `0` (cc65 has
`0x0`).  `scanf` is cc65's.

There's no console screen for `conio.h` (a program that uses it doesn't link), and no shell for `system` to give a line to
(it always gives -1): `hy_spawn` starts a program.

## Where it's used

* `samples/tinyos/programs/wc`, a program on the small sample system ([an operating system of your
  own](../../../docs/09-programming/your-own-os.md#programs-in-c)).
* `tests/ram/t_c` and its bank program, `tests/bank/t_ckid`: the test `cbase`, a check or more of each part of the library.
