/*
** time.c - time command [argument ...]: the command run, then how long it took on fd 2, in seconds and hundredths ("1.25 s").
** The command is a program: a name in /bin, or a path; a script of rc's is run by rc.  Something of the shell's own, or
** several commands: time rc -c '...'.  Its status is the command's.
**   Short times come from the tick, which counts to 65535 (some 5 minutes) and starts again; how many times it did, from the
** clock's seconds.
*/

#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <time.h>
#include <hydra.h>

int main (int argc, char* argv[])
{
    static char path[HY_PATH_MAX + 1], msg[HY_EXIT_MSG_MAX + 1];
    unsigned t;
    unsigned long s, ticks;
    int task, code;

    if (argc < 2 || (argv[1][0] == '-' && argv[1][1])) {
        fputs ("usage: time command [argument ...]\n", stderr);
        hy_exits ("usage");
    }
    if (strlen (argv[1]) + 5 > HY_PATH_MAX) {
        fputs ("time: name too long\n", stderr);
        return 1;
    }
    if (strchr (argv[1], '/') == 0) {
        strcpy (path, "/bin/");
    }
    strcat (path, argv[1]);
    s = hy_time ();
    t = clock ();
    task = hy_spawn (path, argv + 1, 0);
    if (task < 0 && _oserror == HY_E_NOEXEC) {          /* (A script: rc's) */
        argv[0] = "rc";
        argv[1] = path;
        task = hy_spawn ("/bin/rc", argv, 0);
    }
    if (task < 0) {
        fprintf (stderr, "time: %s: %s\n", argv[1], _oserror ? _stroserror (_oserror) : strerror (errno));
        return 1;
    }
    code = hy_wait (task, msg);
    t = (unsigned) clock () - t;
    s = (hy_time () - s) * HY_TICK_HZ;
    ticks = t;
    while (ticks + 0x8000UL < s) {                      /* (The tick's been round once more) */
        ticks += 0x10000UL;
    }
    ticks = (ticks * 100 + HY_TICK_HZ / 2) / HY_TICK_HZ;
    fprintf (stderr, "%lu.%02u s\n", ticks / 100, (unsigned) (ticks % 100));
    if (msg[0]) {
        hy_exits (msg);
    }
    return code;
}
