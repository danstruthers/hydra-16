/*
** hywait.c - hydra.h's waits for several files (on hy_call): FD_WAIT, READ_NOW (apart from hytime.c's: a program takes
** in only what it calls)
*/

#include <hydra.h>

extern struct hy_regs _hy_r;                           /* (hyregs.s's: the calls' registers, shared) */

int __fastcall__ hy_fd_wait (struct hy_waitlist* list, unsigned ticks)
{
    _hy_r.r[0] = (unsigned) list;
    _hy_r.a = ticks;
    _hy_r.x = ticks >> 8;
    return hy_call (HY_FD_WAIT, &_hy_r) ? -1 : _hy_r.a;
}

int __fastcall__ hy_read_now (int fd, void* buf, unsigned n)
{
    _hy_r.a = fd;
    _hy_r.r[0] = (unsigned) buf;
    _hy_r.r[1] = n;
    return hy_call (HY_READ_NOW, &_hy_r) ? -1 : _hy_r.a | (_hy_r.x << 8);
}
