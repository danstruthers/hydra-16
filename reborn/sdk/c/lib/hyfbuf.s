; ****************************************************************************
; hyfbuf.s - the stdio buffers' records, one an fd (hyfile.h's struct hy_fbuf), and what's waiting in them written out
; as the program ends: a destructor, after atexit's functions (cc65's, of priority 17), so what those print goes out too

            .export     __hy_fbuf
            .import     __hy_flushall
            .destructor flush, 2

            .include    "hydra.inc"

            .code
flush:
            jmp         __hy_flushall                       ; (A destructor is its own module's)

            .bss
__hy_fbuf:  .res        FD_MAX * 8
