/*
** hysemw.c - hy_sem_wait: a semaphore taken, waiting for it a while at most (SEM_WAIT: the ticks .X).  A file of its
** own, so only a program that waits so takes it in.
*/

#include <hydra.h>

extern struct hy_regs _hy_r;                           /* (hyregs.s's: the calls' registers, shared) */

int __fastcall__ hy_sem_wait (unsigned char sem, unsigned char ticks)
{
    _hy_r.a = sem;
    _hy_r.x = ticks;
    return hy_call (HY_SEM_WAIT, &_hy_r) ? -1 : 0;
}
