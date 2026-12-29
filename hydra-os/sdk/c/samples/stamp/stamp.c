/*
** stamp.c - each line of its input with the time it came, and a word when nothing has come for a while: a pipe, the
** keys and two timers waited for at once (event.h).  q ends it before its input does; the space bar draws a line.
**   % {echo one; sleep 1; echo two} | /sd/0/sample/c/stamp
**     0.0  one
**     1.0  two
**   2 lines in 1.0 seconds
** stamp N: a word after N seconds of nothing (5, if it isn't said).
*/

#include <stdio.h>
#include <stdlib.h>
#include <event.h>

static unsigned began, last;                    /* (Ticks: the start, the last line's) */
static unsigned lines, quiet = 5;
static char line[80];
static unsigned char len;

/* The time since the start, in tenths of a second */
static unsigned __fastcall__ tenths (unsigned tick)
{
    return (tick - began) / (HY_TICK_HZ / 10);
}

static void show (void)
{
    unsigned t;

    last = hy_ticks ();
    t = tenths (last);
    line[len] = 0;
    printf ("%4u.%u  %s\n", t / 10, t % 10, line);
    len = 0;
    ++lines;
}

/* What's come from the pipe: whole lines, or a part of one; n = 0 at its end */
static void input (int fd, char* p, int n)
{
    fd = fd;
    if (n <= 0) {
        if (len) {
            show ();
        }
        ev_stop ();
    }
    for (; n > 0; --n, ++p) {
        if (*p == '\n' || len == sizeof line - 1) {
            show ();
        }
        if (*p != '\n') {
            line[len++] = *p;
        }
    }
}

static void key (int k)
{
    if (k == 'q') {
        ev_stop ();
    } else if (k == ' ') {
        printf ("  ------\n");
    }
}

/* Each second: nothing for quiet seconds, and nothing said of it yet? */
static void second (int timer)
{
    static unsigned said;
    unsigned idle = (hy_ticks () - last) / HY_TICK_HZ;

    timer = timer;
    if (idle < quiet) {
        said = 0;
    } else if (!said) {
        said = 1;
        printf ("        (nothing for %u seconds)\n", idle);
    }
}

int main (int argc, char** argv)
{
    unsigned t;

    if (argc > 1) {
        quiet = atoi (argv[1]);
    }
    began = last = hy_ticks ();
    ev_file (0, input);
    ev_keys (key);
    ev_every (HY_TICK_HZ, second);
    ev_run (EV_FOREVER);
    t = tenths (hy_ticks ());
    printf ("%u lines in %u.%u seconds\n", lines, t / 10, t % 10);
    return 0;
}
