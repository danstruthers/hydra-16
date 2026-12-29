/*
** event.c - event.h's: keys, files, timers and signals, each its function, called as they come.
**   A file is read with READ_NOW till there's nothing there (its state DRY), then waited for with FD_WAIT, whose counts
** are from before those reads: so what comes since ends the wait, and nothing is missed.  The keys are a file too, the
** first: the console's, raw.  A timer is the tick it's due at; the tick count wraps, so none is more than 32767 ahead.
*/

#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <event.h>

#define FRESH               0           /* A file's state: to be read ... */
#define DRY                 1           /*   or nothing there, since its count was taken */

int __fastcall__ _hy_open (const char* name, unsigned char mode);

typedef void (*fn1) (int);
typedef void (*fn3) (int, char*, int);

static struct hy_waitlist list;                              /* (What's waited for, as FD_WAIT has it) */
static unsigned char    nfile;
static unsigned char    fd_of[EV_FILES + 1], state[EV_FILES + 1], count[EV_FILES + 1];
static fn3              fn_of[EV_FILES + 1];
static unsigned char    turn;                               /* (The file that had the last turn) */
static fn1              key_fn;
static int              key_fd = -1, ctl_fd = -1;
static unsigned char    ntimer;
static unsigned         due[EV_TIMERS], period[EV_TIMERS];
static int              id[EV_TIMERS], last_id;
static fn1              timer_fn[EV_TIMERS];
static unsigned char    qhead, qlen;
static fn1              q_fn[EV_SIGNALS];
static int              q_data[EV_SIGNALS];
static unsigned char    stopped;
static char             buf[EV_BUF];

/* ---- What's asked for */

/* The file at i, no more */
static void __fastcall__ drop (unsigned char i)
{
    --nfile;
    for (; i < nfile; ++i) {
        fd_of[i] = fd_of[i + 1];
        state[i] = state[i + 1];
        count[i] = count[i + 1];
        fn_of[i] = fn_of[i + 1];
    }
}

int __fastcall__ ev_file (int fd, void (*f) (int fd, char* buf, int n))
{
    unsigned char i;

    for (i = 0; i < nfile; ++i) {
        if (fd_of[i] == (unsigned char) fd) {
            if (f == 0) {
                drop (i);
                return 0;
            }
            break;
        }
    }
    if (f == 0) {
        return 0;
    }
    if (i == nfile) {
        if (i == EV_FILES + 1 || (i == EV_FILES && key_fn == 0 && key_fd != fd)) {
            errno = ENOMEM;
            return -1;
        }
        ++nfile;
        count[i] = 0;
    }
    fd_of[i] = fd;
    fn_of[i] = f;
    state[i] = FRESH;
    return 0;
}

static void cooked (void)
{
    if (ctl_fd >= 0) {
        write (ctl_fd, "rawoff", 6);
        close (ctl_fd);
        close (key_fd);
        ctl_fd = key_fd = -1;
    }
}

/* The keys' as a file's function: each byte a key */
#pragma warn (unused-param, push, off)
static void keys (int fd, char* p, int n)
{
    if (n > 0) {
        key_fn ((unsigned char) *p);
    }
}
#pragma warn (unused-param, pop)

int __fastcall__ ev_keys (void (*f) (int key))
{
    static unsigned char exits;

    if (f == 0) {
        if (key_fd >= 0) {
            ev_file (key_fd, 0);
        }
        key_fn = 0;
        cooked ();
        return 0;
    }
    if (key_fd < 0) {
        if ((ctl_fd = _hy_open ("/dev/consctl", HY_O_WRITE)) < 0) {
            return -1;
        }
        if ((key_fd = _hy_open ("/dev/cons", HY_O_READ)) < 0) {
            close (ctl_fd);
            ctl_fd = -1;
            return -1;
        }
        write (ctl_fd, "rawon", 5);
        if (exits == 0) {
            exits = 1;
            atexit (cooked);
        }
    }
    key_fn = f;
    return ev_file (key_fd, keys);
}

static int __fastcall__ timer (unsigned ticks, fn1 f, unsigned char again)
{
    if (ntimer == EV_TIMERS || ticks > EV_MAX_TICKS) {
        errno = ntimer == EV_TIMERS ? ENOMEM : EINVAL;
        return -1;
    }
    if (++last_id <= 0) {
        last_id = 1;
    }
    due[ntimer] = hy_ticks () + ticks;
    period[ntimer] = again ? (ticks ? ticks : 1) : 0;
    timer_fn[ntimer] = f;
    id[ntimer++] = last_id;
    return last_id;
}

int __fastcall__ ev_after (unsigned ticks, void (*f) (int timer))
{
    return timer (ticks, f, 0);
}

int __fastcall__ ev_every (unsigned ticks, void (*f) (int timer))
{
    return timer (ticks, f, 1);
}

/* The timer at i, no more */
static void __fastcall__ untime (unsigned char i)
{
    --ntimer;
    for (; i < ntimer; ++i) {
        due[i] = due[i + 1];
        period[i] = period[i + 1];
        timer_fn[i] = timer_fn[i + 1];
        id[i] = id[i + 1];
    }
}

void __fastcall__ ev_cancel (int t)
{
    unsigned char i;

    for (i = 0; i < ntimer; ++i) {
        if (id[i] == t) {
            untime (i);
            return;
        }
    }
}

int __fastcall__ ev_signal (void (*f) (int data), int data)
{
    unsigned char i;

    if (qlen == EV_SIGNALS) {
        errno = ENOMEM;
        return -1;
    }
    i = (qhead + qlen) % EV_SIGNALS;
    q_fn[i] = f;
    q_data[i] = data;
    ++qlen;
    return 0;
}

void ev_stop (void)
{
    stopped = 1;
}

/* ---- Running them */

/* The timer due first (the first made, of two at once), and how long till then into *left: its place; EV_TIMERS, none */
static unsigned char __fastcall__ first (int* left)
{
    unsigned now = hy_ticks ();
    unsigned char i, at = EV_TIMERS;
    int n, least = 0;

    for (i = 0; i < ntimer; ++i) {
        n = due[i] - now;
        if (at == EV_TIMERS || n < least || (n == least && id[i] < id[at])) {
            at = i;
            least = n;
        }
    }
    *left = least;
    return at;
}

/* The timer at i, its time come: its function called, its next turn (if it has one) this one's time and its period, or
** from now, if that's past */
static void __fastcall__ timed (unsigned char i)
{
    fn1 f = timer_fn[i];
    int t = id[i];
    unsigned now;

    if (period[i]) {
        now = hy_ticks ();
        due[i] += period[i];
        if ((int) (due[i] - now) < 0) {
            due[i] = now;
        }
    } else {
        untime (i);
    }
    f (t);
}

/* A file with something there read, the one after the last one's turn first, and its function called.  0: none has */
static unsigned char some (void)
{
    unsigned char k, i;
    int n, fd;
    fn3 f;

    for (k = nfile; k; --k) {
        if (++turn >= nfile) {
            turn = 0;
        }
        i = turn;
        if (state[i] == FRESH) {
            fd = fd_of[i];
            n = hy_read_now (fd, buf, fd == key_fd ? 1 : EV_BUF);
            if (n < 0 && errno == EAGAIN) {
                state[i] = DRY;
            } else if (n >= 0 || errno != EINTR) {
                f = fn_of[i];
                if (n <= 0) {
                    drop (i);
                    --turn;                                 /* (The next one's in its place) */
                }
                f (fd, buf, n);
                return 1;
            }
        }
    }
    return 0;
}

/* Up to n ticks, till something has happened where any of the files are: they're to be read again (it may be
** another's: the read says).  What's been printed is seen first.  1: something has */
static unsigned char __fastcall__ hear (unsigned n)
{
    unsigned char i;
    int r;

    if (n) {
        fflush (stdout);
    }
    for (i = 0; i < nfile; ++i) {
        list.f[i].fd = fd_of[i];
        list.f[i].count = count[i];
    }
    list.n = nfile;
    r = hy_fd_wait (&list, n);
    if (r < 0 && errno != EINTR) {                          /* (More servers than it can wait for: a look each tick) */
        if (n) {
            hy_sleep_ticks (1);
        }
        r = 1;
    }
    if (r > 0) {
        for (i = 0; i < nfile; ++i) {
            count[i] = list.f[i].count;
            state[i] = FRESH;
        }
        return 1;
    }
    return 0;
}

/* What's come: signals in rounds, and between two, at a new tick, a timer's turn or a file's.  The time's looked at once
** a round, after the first; ev_run (0) goes round once for each file and timer there is, or till there's nothing */
int __fastcall__ ev_run (unsigned ticks)
{
    unsigned began = hy_ticks (), was = began;
    unsigned char round = 0, i, timers = 0, looked = 0;
    int left, n;
    fn1 f;

    stopped = 0;
    for (;;) {
        if (stopped) {
            return 1;
        }
        if (qlen && round) {                                /* A signal, of this round */
            --round;
            f = q_fn[qhead];
            n = q_data[qhead];
            qhead = (qhead + 1) % EV_SIGNALS;
            --qlen;
            f (n);
            continue;
        }
        round = qlen;                                       /* The rest's turn: at once, or at a new tick */
        if (qlen) {
            if (hy_ticks () == was) {
                continue;
            }
            was = hy_ticks ();
            hear (0);
        }
        if (ticks == 0 ? looked > nfile + ntimer : looked && ticks != EV_FOREVER && hy_ticks () - began >= ticks) {
            return 0;
        }
        if (looked < 255) {
            ++looked;
        }
        i = first (&n);
        if (i < EV_TIMERS && n <= 0 && !timers) {
            timers = 1;                                     /* (A file's next, if there's one) */
            timed (i);
            continue;
        }
        timers = 0;
        if (some ()) {
            continue;
        }
        if (i < EV_TIMERS && n <= 0) {
            timed (i);
            continue;
        }
        if (qlen) {
            continue;
        }
        if (nfile == 0 && ntimer == 0) {
            return 0;
        }
        if (i == EV_TIMERS) {
            n = EV_MAX_TICKS;
        }
        if (ticks != EV_FOREVER) {
            left = ticks - (hy_ticks () - began);
            if (left <= 0) {
                if (hear (0)) {
                    continue;
                }
                return 0;
            }
            if (left < n) {
                n = left;
            }
        }
        hear (n);
    }
}
