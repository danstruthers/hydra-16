/*
** hychild.c - hydra.h's hy_wait (on hy_call): a task this one started waited for; apart from hyspawn.s's hy_spawn, for a
** program that only waits doesn't want stdio and malloc for it.  A failed call returns -1 (errno and _oserror set:
** hy_call).
*/

#include <hydra.h>

extern struct hy_regs _hy_r;                           /* (hyregs.s's: the calls' registers, shared) */

int __fastcall__ hy_wait (int task, char* msg)
{
    _hy_r.a = task < 0 ? 0xFF : task;
    _hy_r.r[0] = (unsigned) msg;
    return hy_call (HY_WAIT, &_hy_r) ? -1 : _hy_r.x;
}
