# Part Five. Machine Language

Underneath every program on the Hydra, HyForth, hylang and HyBASIC included, the processor is doing one simple
thing over and over. It reads an instruction from memory and does it. This part goes down to that level.

It starts with the 65C02 processor itself. Then it shows you three tools for programming it directly. The
**assembler** turns your instructions into machine code. The **disassembler** turns machine code back into
instructions you can read. And the **debugger** runs a program one instruction at a time while you watch.
Appendix D lists every instruction.

* Chapter 26. The 65C02
* Chapter 27. The Assembler
* Chapter 28. The Disassembler
* Chapter 29. The Debugger
