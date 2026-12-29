/*
** hyspeed.c - hy_speed: this task's speed (SPEED: 7.16 MHz, or slow mode's 3.58), set or asked.  A file of its own, so
** only a program that asks for it takes it in.
*/

#include <hydra.h>

unsigned char __fastcall__ hy_speed (unsigned char speed)
{
    static struct hy_regs r;

    r.a = speed;
    hy_call (HY_SPEED, &r);
    return r.a;
}
