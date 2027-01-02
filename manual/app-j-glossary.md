# Appendix J. Glossary

The words this book uses, and what they mean. The number in brackets after a word is the section where it's
explained in full.

**9P.** The way Plan 9 computers share files, by which a PC can use the Hydra's (11.10).

**Accumulator.** The 65C02's A register, where its arithmetic and logic are done (30.3).

**ACIA.** Asynchronous Communications Interface Adapter: the 65C51 chip, U3, that runs the serial port (9.2).

**Address.** The number of a byte in memory. The 65C02's addresses go from $0000 to $FFFF (9.2).

**Addressing mode.** The way an instruction says which byte it works on: `#$41`, `$22,x`, `($22),y` ... (30.6).

**Argument.** A word given to a command after its name: in `ls -l /rom`, `-l` and `/rom` are arguments (10.2).

**Array.** A numbered row of values under one name: `SCORES(3)` is the fourth value in `SCORES` (25.10).

**ASCII.** The standard code for characters, from 0 to 127: `A` is 65 (Appendix E).

**Assembler.** A program that turns assembly language into machine code. The Hydra's is `as` (Chapter 31).

**Assembly language.** A program written with the processor's instruction names, like `LDA`, instead of numbers
(30.1).

**Background.** Where a program runs that the shell doesn't wait for: a command with `&` after it (10.3, 9.5).

**Bank.** A piece of a bigger memory that can be shown through a window in the 65C02's 64K. A RAM bank is 8K, seen
at $8000, and a ROM bank is 16K, seen at $A000 (9.2).

**Bank program.** A program that runs from a RAM bank, inside the shell's own task, as most commands do (32.6).

**Base.** How many digits a way of writing numbers uses: 10 for decimal, 2 for binary, 16 for hex (1.6, 20.3).

**Base string.** The text that names a base in HydraOS's languages: `x` for hex, `b` for binary, `7r` for base 7
(20.3).

**Battery.** The coin-shaped CR2032 cell in the holder BT1, which keeps the time chip counting while the Hydra is
switched off (5.5).

**Baud.** A serial line's speed, in bits a second. At 9600 baud, about 960 characters go by each second (6.2, 6.5).

**Binary.** Numbers written in base 2, with only the digits 0 and 1 (1.6).

**Bind.** To make a file or directory appear at another name in the namespace (11.5).

**Bit.** A binary digit, 0 or 1: the smallest piece of information (1.6).

**Bitmap.** A picture made of dots, each dot's colour kept in memory (18.4).

**Block.** A piece of a disk: 512 bytes on HydraFS (16.5). In HyForth, a numbered 1K piece of a file of blocks
(22.11).

**BMX.** A kind of picture file, the Commander X16's, which `surf` can show (28.7).

**Boot.** Starting the computer: everything from the reset to the first prompt (Chapter 9).

**Boot script.** The file `/lib/boot`: the commands init runs as the Hydra starts, which start most of the drivers
(9.4).

**Breakpoint.** A place in a program where the debugger stops it (33.5).

**BSS.** The part of a program for variables that start as zero. It isn't stored in the program's file (31.8).

**Bug.** A mistake in a program. Finding bugs is **debugging** (Chapter 33).

**Bus.** The wires that carry addresses, data and control signals between the processor and the other chips (1.2).

**Byte.** Eight bits: a number from 0 to 255 (1.6).

**Call registers.** r0 to r15: sixteen 2-byte places on the zero page, for passing values to and from system calls
(9.3).

**Capacitor.** A part that stores a little electric charge. Most of the Hydra's capacitors sit beside a chip and
smooth out its power (3.4).

**Card.** A board that plugs into one of the Hydra's slots, like the Vera X; or an SD card.

**Carrier card.** A card whose main job is to hold another board. The Vera X's joins the VERA X module to slot 0
(7.1).

**Carry.** The C flag: the bit carried out of an addition, or shifted out of a byte (30.8).

**Cell.** In HyForth, one item on the stack: 16 bits (21.2).

**Channel.** One voice of the sound chips. The Hydra has 24: 8 on the YM2151 and 16 on the Vera X (Chapter 17).

**Chip.** An integrated circuit: a tiny circuit in a plastic package with metal legs (3.4).

**Chrome.** The lines the console draws around its windows: the bar, each window's header and footer (12.7).

**Claim.** To take a device, or part of one, for one program alone (14.6).

**Clock.** The signal whose ticks pace the processor: 7.16 million a second, or 3.58 million in slow mode (1.2,
9.2). Also the clock chip, which keeps the date and time: see **Time chip** (19.5).

**Closed scope.** In hylang, a place to run code that has only the names it's given (24.13).

**Cluster.** The piece of a disk that HydraFS hands out to files: a few blocks together (16.5).

**CMOS.** A way of making chips that uses very little power, but that static electricity can damage (3.3).

**Command.** A line typed for the shell to do, or a program that the shell runs (10.2).

**Comment.** Text in a program for people to read, which the computer skips.

**Compressed file.** A file kept in fewer bytes, which HydraOS unpacks as a program reads it (16.8).

**Console.** The keyboard and screen you use the Hydra through: the serial terminal (Chapter 15), or the Vera X's
screen and keyboard, which are a second console with a shell of its own (18.2).

**Constant.** A name for a value that doesn't change.

**Continuation.** In hylang, the rest of a run that was stopped in the middle, as a function that goes on with it
(24.12).

**Control character.** A code from 0 to 31 that tells a terminal to do something, instead of printing (Appendix E).

**Control file.** A device's file, usually called `ctl`, that takes commands written to it as text (14.4).

**Cooked mode.** The console's usual mode, in which a program gets a whole line at a time (15.2).

**Crystal.** A sliver of quartz that vibrates at an exact rate. The Hydra's oscillators, Y1 and Y2, each have one
inside; Y3 is a bare crystal, whose beats the time chip counts (3.4).

**Current directory.** The directory a program is "in". A file name that doesn't start with `/` is looked for there
(11.1).

**Cursor.** The mark on the screen that shows where the next character you type will go (8.3).

**Cycle.** One tick of the processor's clock (30.12).

**Database.** A file of records, kept in tables, that can be searched and changed safely. The Hydra's are HyBase's
(29.1).

**Debugger.** A program that runs another one step by step, to find its bugs: `db` (Chapter 33).

**Decimal.** Base 10, the usual way of writing numbers (1.6).

**Device.** A part of the Hydra that does input or output: the serial port, the sound chips, the SD card (Chapter
14).

**Dictionary.** In HyForth, the list of all the words it knows (21.5).

**Diode.** A part that lets electricity through one way only. The band marks one end (7.3).

**DIP.** Dual in-line package: a chip with two rows of legs, the kind that fits a socket (3.4).

**Directive.** An instruction to the assembler itself, starting with a dot: `.byte` (31.4).

**Directory.** A file that holds other files: a folder (11.1).

**Disassembler.** A program that turns machine code back into assembly language: `dis` (Chapter 32).

**Driver.** A program that looks after a device, and gives other programs files to use it with (Chapter 14).

**Editor.** A program for typing and changing text. The Hydra has two: `edit`, which uses the whole screen (8.6), and
`ed`, which works a line at a time.

**Emulator.** A program that imitates a computer. The Hydra emulator runs HydraOS on a PC (Chapter 2).

**Environment.** A task's variables, each a name and a value, which programs can read, like `$path` and `$window`
(10.4).

**Error code.** A number that says what went wrong in a system call (Appendix G).

**Escape sequence.** A few characters starting with ESC that tell a terminal to move the cursor, change colour, and
so on (15.7).

**Event.** Something that happens at a time a program didn't choose, such as a key pressed. The program says what to
do when it comes (22.10, 24.9, 26.9), and so can a page of the grid (28.5).

**Expression.** A calculation, like `ROWS + 1`.

**File.** A named piece of data on a disk. In HydraOS, devices are files too (Chapter 11).

**File descriptor (fd).** A small number that stands for a file a program has open (31.13).

**Firmware.** A program that lives inside a chip, like the one in the Vera X card's U3 (4.7).

**Flag.** A bit that says yes or no, like the 65C02's N, V, D, I, Z and C flags (30.3). In Forth, a true or false
value (21.7). Also an option, like `-l`.

**Flash ROM.** ROM that can be erased and programmed again electrically (4.1).

**Flow control.** A way for a receiver to tell a sender to wait: the Hydra's is XON/XOFF (15.6).

**Flux.** The cleaner inside solder (and in flux pens) that lets melted solder stick to metal (3.5).

**FM synthesis.** Making sounds by changing one wave's frequency with another wave: the YM2151's way (17.1).

**Font.** The pictures of the characters, 8 dots by 8 on the Vera X (Appendix E).

**FPGA.** Field-programmable gate array: a chip that becomes whatever circuit is loaded into it. The Vera X is one
(18.1).

**Freeze.** In hylang, to turn a value into text that can be kept in a file, and made the value again (**thaw**)
(24.14).

**Function.** A named piece of a program that can be given values (its arguments) and gives one back.

**Fuse.** A part that cuts the power off when too much current flows. The Hydra's three, F1 to F3, are resettable: they
let the power through again once they cool (3.4). Also a setting inside a chip, made when it's programmed (4.5, 4.7).

**GAL.** A chip full of logic gates whose wiring is set by programming it. The Hydra has six: U8, U9, U10, U27,
U29 and U47 (1.4, 4.5).

**Gateware.** The configuration that makes an FPGA chip, like the Vera X's, into a particular circuit.

**Grid.** Pages with links between them, on many computers, which the Hydra shows with `textsurf` and `surf` (28.1).

**Group.** Windows that belong together: a shell's, and those opened from it (12.3). A **note group** is a group of
tasks: see **Note**.

**Handler.** The word, function or routine that a program gives to be called when an event comes (22.10, 24.9, 26.9).

**Hash.** In hylang, a table that finds a value by its name, which is called its key (23.12).

**Header.** A row of metal pins on a board (3.4). Also the first 48 bytes of a program file, which describe it (31.8).

**Hexadecimal (hex).** Base 16: the digits 0 to 9 and A to F. $FF is 255 (1.6).

**Host.** A computer that has files or pages for others to read (28.1).

**HydraFS.** The Hydra's file system: the way it keeps files on its disks (16.5).

**HydraOS.** The Hydra's operating system (1.5).

**I/O.** Input and output (1.2).

**I²C.** A bus of two wires for talking to small chips, on the I/O header (19.3).

**IDML.** The language the grid's pages are written in: words, with marks such as `~b{bold}` (28.2).

**Index.** In a database, a list kept of one column, in order, which makes searching it quick (29.13).

**Index register.** X or Y: registers for counting, and for stepping through tables (30.3).

**Instruction.** One step the processor can do (30.1).

**Integer.** A whole number (20.1).

**Interrupt.** A signal from a chip that makes the processor stop what it's doing to deal with it (30.11).

**Jumper.** A small cap that connects two pins of a header (5.6).

**Kernel.** The heart of HydraOS, which runs the tasks, the files and the namespaces (9.3).

**Key.** A button of the keyboard. Also the name that finds a value in a hash (23.12), or a record in a database
(29.1), and the secret that a seal is made with (24.15).

**Label.** A name for a place in an assembly language program (31.5).

**LED.** Light-emitting diode: a small coloured light. It lights only one way round (5.8, 19.1).

**Library.** A collection of words, functions or routines that programs can use.

**Link.** A place in a page that leads to another page (28.3). In a database, a column that leads to a record in another
table (29.12).

**List.** In hylang, values in order, written in braces or parentheses. Lists are the language's main way to keep
things together (23.6).

**Little-endian.** Keeping a 16-bit number with its low byte first, as the 65C02 does (30.2).

**Login shell.** The shell each window starts with (10.16).

**Look.** In a page of the grid, how one kind of element is shown: its colours, its edge, its place (28.4).

**Loop.** A part of a program that's done again and again: until a count runs out, or while something stays true
(21.9, 23.9, 25.8).

**Machine code.** A program as the processor reads it: bytes (30.1).

**Macro.** A named piece of source that is put in wherever its name is used (31.11).

**Memory card.** A small board with four RAM chips of 2 MB each, which plugs into a memory slot. The card in memory
slot 0 holds the shared RAM and RAM modules 0 to 2 (5.7).

**Memory slot.** One of the four connectors for memory cards, J1, J2, J6 and J7: memory slot 0 to memory slot 3
(5.2, 5.7).

**Microcontroller.** A whole small computer in one chip, with its own processor, memory and program (4.1).

**MIDI.** Musical Instrument Digital Interface: the standard that electronic instruments use. The Hydra borrows its
note numbers (60 is middle C) and its lists of instruments and drums (17.2, 17.4).

**MML.** Music Macro Language: a tune written as text, like `cdefg`. `play` and all three languages can play it
(17.6).

**Mnemonic.** An instruction's short name, like `LDA` (30.1).

**Module.** A program or driver kept in the paged ROM (9.4). Also a **RAM module**: 2 MB of RAM, one chip on a memory
card, which gives each task 16 banks of its own (5.7).

**Modulus.** A complex number's size, which is its distance from 0: the square root of its two parts squared and
added. `abs` gives it, so `abs(3-4i)` is 5 (20.1).

**Monitor.** The emulator's own command line, for looking inside the processor (2.4).

**Mount.** To attach a device's files to the namespace (11.5).

**Multitasking.** Running several programs at once, by giving each a short turn at the processor, many times a second
(9.3).

**Namespace.** The tree of names a task sees, made by binds and mounts (11.5).

**Native function.** In hylang, a function that's turned into machine code, so that it's quicker. It knows only whole numbers of 16
bits (24.17).

**Note.** A message to a task, like the `interrupt` that <kbd>CTRL</kbd>-<kbd>C</kbd> sends. A **note group** is the tasks that
get a note together (9.5).

**Octal.** Base 8: the digits 0 to 7 (20.3).

**Opcode.** The number of an instruction (30.1).

**Operand.** What an instruction works on: a number, or an address (30.1).

**Operating system.** The program that runs a computer, and the other programs on it (1.5).

**Option.** A word starting with `-` that changes what a command does: the `-l` in `ls -l` (10.2).

**Oscillator.** A part that makes a steady beat. The Hydra's two, Y1 and Y2, are each a crystal and its circuit in a
metal can: Y1 gives the beat for its clocks, and Y2 the serial port's (1.4, 3.4).

**Page.** 256 bytes of memory, from $xx00 to $xxFF (30.5). Also one 4K page of the kernel's ROM (9.2).

**Page (of the grid).** A file of text in IDML, shown by `textsurf` and `surf` (28.1).

**Paged ROM.** The Hydra's ROM of up to 4 MB, seen 16K at a time at $A000 (9.2).

**Palette.** The colours a screen can show (18.5).

**Parameter.** A name for a value that a function or macro is given.

**Partition.** A part of a disk that's used as if it were a disk of its own (16.2).

**Patch.** The settings that make the sound chip sound like an instrument (17.4).

**Path.** A file's name with its directories: `/sd/0/sample/hi` (11.1).

**Pattern.** A word with `*`, `?` or `[` in it, which stands for every name that matches it (10.10). `grep` has
patterns of its own, for lines (Chapter 13).

**PCM.** Pulse-code modulation: recorded sound, kept as a long row of numbers. The Vera X plays it (17.8).

**Pipe.** A connection that carries one program's output into another's input: `|` (10.7).

**PLCC.** Plastic leaded chip carrier: a square chip with legs on all four sides, like the kernel ROM, U6 (3.4).

**Pointer.** An address kept in memory, which points at something else (30.6).

**Port.** A group of 16 addresses for a chip (9.2); or a connector.

**POST.** Power-on self test: the checks of its memory that the Hydra makes each time it starts (9.4).

**Principal value.** The answer a function gives when there's more than one it could give. For a square root, it's
the one whose real part is above 0. For a logarithm, it's the one whose angle is above -pi and at most pi (20.2).

**Processor.** The chip that runs programs: the W65C02S (Chapter 30).

**Profile.** The file of commands that a login shell runs as it starts (10.16).

**Program.** A list of instructions for a computer (1.1). On the Hydra, a file you can run by typing its name (8.8).

**Prompt.** What a program prints when it's waiting for you to type, like `0:/>`.

**PSG.** The Vera X's programmable sound generator, with 16 simple voices (17.1).

**RAM.** Random-access memory: memory that can be read and written, and forgets everything when the power goes off.

**RAM disk.** A disk made of RAM: `/ram`, and the shared one, `/sram` (11.3, 16.3).

**Raw mode.** The console's mode in which a program gets each key as it's pressed (15.3).

**Record.** In a database, everything kept about one thing: a row of a table (29.1). In HyBASIC, a variable with named
fields (26.4).

**Recursion.** A function (or word) that calls itself (21.14).

**Redirection.** Sending a program's output to a file, or taking its input from one: `>` and `<` (10.6).

**Register.** A small memory inside the processor, like A, X and Y (30.3). Also a chip's control location, or one of
the Hydra's own registers, T, U, V and W (9.2).

**Reset.** Starting the processor again from the beginning, as the reset button does (9.1).

**Resistor.** A part that limits the flow of electric current (3.4).

**ROM.** Read-only memory, which keeps what's in it without power.

**ROM disk.** The files kept in the paged ROM: `/rom` (16.3).

**ROM image.** A file with a copy of every byte that goes into a ROM chip (4.2).

**Root.** The directory at the top of the tree of files, written `/` (8.5, 11.1).

**RS-232.** The standard for serial ports like the Hydra's J3: its plug, and its voltages (6.1).

**Scheduler.** The part of the kernel that decides which task runs next (9.3).

**Script.** A file of commands for a shell or a language to run (10.13).

**SD card.** The small memory card the Hydra uses as a disk (16.2).

**Seal.** In hylang, 64 characters in front of a text, which show whether anybody has changed it (24.15).

**Seat.** One of the two places to type at a Hydra with a Vera X: its own screen and keyboard, or the PC (8.12).

**Segment.** A part of an assembly language program: `CODE`, `DATA`, `BSS` ... (31.8). Also a shared memory segment
(19.9).

**Serial port.** The connector J3, which sends and receives data one bit at a time: the Hydra's console (15.6).

**Server.** A driver with files of its own (14.2).

**Shell.** The program that reads your commands and runs them: HyForth, rc, hylang or HyBASIC (Chapter 10).

**Slot.** One of the six connectors for expansion cards, J12 to J17: slot 0 to slot 5 (1.4). The memory cards' are
the memory slots.

**Slow mode.** The processor running at 3.58 MHz, half its speed, while W7, the W register's top bit, is set (9.2).
Each task has its own speed.

**Snarf buffer.** The console's clipboard, `/dev/snarf`: what was copied in one window, to paste into another (12.5).

**Socket.** A holder soldered to the board, which a chip plugs into (3.4).

**Solder.** A metal that melts at a low temperature, used to join parts to the board (3.5).

**Source.** A program as it's written, as text.

**SPI.** A simple serial bus for chips and cards. The Hydra has eight SPI device headers (19.4).

**Sprite.** A small picture that can move over the screen without changing what's under it (18.5).

**Stack.** A pile of values where the last one put on is the first taken off. The 65C02 has one (30.10), and so
does Forth (21.2).

**Standard input, output and error.** A program's file descriptors 0, 1 and 2. They're usually the keyboard and the
screen (31.13).

**Status.** What a program reports when it ends. It's an exit code, which is 0 for success, and sometimes a
message that says what went wrong (10.9).

**String.** Text, as a value in a program.

**Subroutine.** A piece of code that's called with `JSR` and returns with `RTS` (30.10).

**SURF.** The address of a page of the grid, such as `grid!mars/club.idml` (28.1).

**Surface-mount.** A part soldered onto pads on the board's surface, with no holes. The memory card's RAM chips are
(3.4).

**Switch register.** The byte at $FFF4 that reads the eight switches on J8 (5.6).

**System call.** A request from a program to HydraOS: open a file, start a program, wait (31.13).

**Table.** In a database, a set of records with the same columns (29.1).

**Task.** One of the sixteen programs the Hydra can run at once, each with its own 32K of memory (9.3).

**Terminal.** A screen and keyboard for a computer; or a program that acts as one (6.2).

**Through-hole.** A part whose legs go through holes in the board and are soldered on the other side. All the main
board's parts are (3.5).

**Tick.** One of HydraOS's timer interrupts: 200 a second (9.3).

**Time chip.** U22, an MCP7940N, which keeps the date and time by counting the beats of its crystal, Y3, and runs on
its battery while the Hydra is off (5.5, 19.5).

**Two's complement.** The way a byte holds a negative number: $FF is -1 (30.2).

**Union directory.** A directory made of several directories, which are searched in turn (11.7).

**Usage.** A line that shows how to type a command: its options, and its arguments, with the ones you can leave out in
square brackets (8.10).

**Variable.** A name for a value that can change.

**Vector.** An address, kept at a known place in memory, that tells the processor where to go: when it's reset (9.1),
or for an interrupt (30.11).

**VERA.** The video chip on the Vera X card (18.1).

**VIA.** Versatile Interface Adapter: the 65C22 chip, U2, with the Hydra's timer and its I/O pins (9.2).

**Window.** A part of the 65C02's 64K through which a bigger memory is seen (9.2). Also one of the console's text
windows (Chapter 12).

**Word.** In Forth, a named command (21.1). Also a 16-bit value.

**XON and XOFF.** The two bytes of the serial port's flow control: XOFF ($13) asks the terminal to stop sending,
and XON ($11) asks it to go on (15.6).

**YM2151.** The Hydra's sound chip: a Yamaha FM synthesizer with eight voices (17.1).

**Zero page.** The first 256 bytes of memory, $0000 to $00FF, which the 65C02 reaches with shorter, quicker
instructions (30.5).

**ZSM.** The kind of song file that `play` plays: the sound chips' settings, moment by moment (17.7).
