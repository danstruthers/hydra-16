/*
** t_event.c - the C library's events (event.h) tried, the test cevents': signals in order, a full queue, a run's end
** and what it leaves for the next; timers by their time and then as made, again and again without drifting, cancelled
** (by themselves, by another), too many, too long; pipes: what's come, more than one read's, both ends, several at
** once, a bad fd; everything's turn beside a function that signals itself again; ev_run's own time, and none; and last
** the keys typed at it (abc, then q).  An "ok" or "not ok" line each, then "t_event: PASS" (or FAIL).
*/

#include <stdio.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <hydra.h>
#include <event.h>

static unsigned char fails;
static char log_[64];                           /* What was called, a letter each */
static unsigned char nlog;
static int seen, busy, turns;
static unsigned char going;
static unsigned total;
static int victim;
static int rd[3], wr[3];

static void __fastcall__ ok (unsigned char c, const char* what)
{
    printf ("%s - %s\n", c ? "ok" : "not ok", what);
    fails += !c;
}

static void __fastcall__ note (char c)
{
    if (nlog < sizeof log_ - 1) {
        log_[nlog++] = c;
        log_[nlog] = 0;
    }
}

/* What was called was this; and the log's empty again */
static unsigned char __fastcall__ was (const char* s)
{
    unsigned char same = strcmp (log_, s) == 0;

    if (!same) {
        printf ("(%s, not %s)\n", log_, s);
    }
    nlog = 0;
    log_[0] = 0;
    return same;
}

static void __fastcall__ a_pipe (unsigned char i)
{
    struct hy_regs r;

    hy_call (HY_PIPE, &r);
    rd[i] = r.a;
    wr[i] = r.x;
}

/* ---- The functions called */

static void letter (int c)
{
    note (c);
}

static void twice (int c)                       /* (Itself, and two more after what's waiting) */
{
    note (c);
    ev_signal (letter, 'x');
    ev_signal (letter, 'y');
}

static void ends (int c)
{
    note (c);
    ev_stop ();
}

static void again (int d)                       /* (A signal to itself while going: the queue's never empty) */
{
    ++busy;
    if (going) {
        ev_signal (again, d);
    }
}

static void ta (int t) { t = t; note ('a'); }
static void tb (int t) { t = t; note ('b'); }
static void tc (int t) { t = t; note ('c'); }

static void five (int t)
{
    if (++seen == 5) {
        ev_cancel (t);
    }
}

static void kill (int t)
{
    t = t;
    note ('k');
    ev_cancel (victim);
}

static void fifty (int t)
{
    t = t;
    if (++seen == 50) {
        ev_stop ();
    }
}

static void turned (int t)
{
    t = t;
    if (++turns == 5) {
        ev_stop ();
    }
}

static void got (int fd, char* p, int n)
{
    if (n > 0) {
        total += n;
        while (n--) {
            if (*p++ != 'z') {
                note ('?');
            }
        }
    } else {
        note (n ? '-' : '.');
        close (fd);
    }
}

static void letters (int fd, char* p, int n)
{
    fd = fd;
    while (n-- > 0) {
        note (*p++);
    }
}

static void feed (int t)
{
    static char z[100];

    memset (z, 'z', sizeof z);
    write (wr[0], z, sizeof z);
    if (++seen == 12) {
        ev_cancel (t);
        close (wr[0]);
    }
}

static void key (int k)
{
    if (k == 'q') {
        ev_stop ();
    } else {
        note (k);
    }
}

int main (void)
{
    unsigned char i;
    unsigned t;
    int r, x;

    /* Signals */
    ok (ev_run (EV_FOREVER) == 0, "nothing to wait for: ended at once");
    ev_signal (twice, '1');
    ev_signal (letter, '2');
    r = ev_run (EV_FOREVER);
    ok (was ("12xy") && r == 0, "signals in order, those made meanwhile after them");
    for (i = 0; i < EV_SIGNALS; ++i) {
        r = ev_signal (letter, 'a' + i);
    }
    x = ev_signal (letter, 'z');
    ok (r == 0 && x == -1 && errno == ENOMEM, "a full queue: refused, ENOMEM");
    ev_run (EV_FOREVER);
    ok (was ("abcdefghijklmnop"), "and what was in it called");
    ev_signal (letter, 'a');
    ev_signal (ends, 'b');
    ev_signal (letter, 'c');
    r = ev_run (EV_FOREVER);
    ok (was ("ab") && r == 1, "ev_stop: the run ended after its function");
    r = ev_run (EV_FOREVER);
    ok (was ("c") && r == 0, "what was left, the next run's");
    going = 1;
    ev_signal (again, 1);
    t = hy_ticks ();
    r = ev_run (20);
    t = hy_ticks () - t;
    ok (r == 0 && t >= 20 && t < 23 && busy > 20, "a function that signals itself for ever: the run's time still ends it");
    x = ev_every (1, turned);
    a_pipe (1);
    ev_file (rd[1], letters);
    write (wr[1], "hi", 2);
    r = ev_run (100);
    ok (was ("hi") && r == 1, "beside it a timer and a file have their turns");
    going = 0;
    ev_file (rd[1], 0);
    ev_cancel (x);
    ok (ev_run (EV_FOREVER) == 0, "the file and the timer no more: nothing to wait for");

    /* Timers */
    ev_after (6, tc);
    ev_after (2, ta);
    ev_after (4, tb);
    ev_after (4, ta);
    ev_after (4, tc);
    t = hy_ticks ();
    ev_run (EV_FOREVER);
    t = hy_ticks () - t;
    ok (was ("abacc") && t >= 5 && t < 9, "timers by their time, two at once as they were made");
    ev_every (2, five);
    r = ev_run (EV_FOREVER);
    ok (seen == 5 && r == 0, "again and again, till its own function cancels it");
    victim = ev_after (6, tb);
    ev_after (3, kill);
    ev_after (9, tc);
    ev_run (EV_FOREVER);
    ok (was ("kc"), "one cancelled by another");
    ev_cancel (victim);
    ev_cancel (9999);
    ok (ev_run (0) == 0, "cancelled again, or never made: nothing");
    seen = 0;
    x = ev_every (4, fifty);
    t = hy_ticks ();
    r = ev_run (EV_FOREVER);
    t = hy_ticks () - t;
    ev_cancel (x);
    ok (r == 1 && t >= 199 && t < 204, "50 turns of 4 ticks: 200, no drift");
    for (i = 0; i < EV_TIMERS; ++i) {
        r = ev_after (1, ta);
    }
    x = ev_after (1, tb);
    ok (r > 0 && x == -1 && errno == ENOMEM, "one timer more than there's room for: refused, ENOMEM");
    ev_run (EV_FOREVER);
    ok (was ("aaaaaaaa"), "and the eight called");
    ok (ev_after (EV_MAX_TICKS + 1, ta) == -1 && errno == EINVAL, "one too long: refused, EINVAL");
    ev_after (100, ta);
    t = hy_ticks ();
    r = ev_run (10);
    t = hy_ticks () - t;
    ok (r == 0 && t >= 10 && t < 13 && was (""), "ev_run's own time first: ended, the timer still to come");
    r = ev_run (EV_FOREVER);
    ok (r == 0 && was ("a"), "and it comes in the next run");

    /* Files */
    write (wr[1], "abc", 3);
    ev_file (rd[1], letters);
    ok (ev_run (0) == 0 && was ("abc"), "ev_run (0): what's there now");
    ok (ev_run (0) == 0 && was (""), "nothing there: nothing");
    write (wr[1], "de", 2);
    ok (ev_run (0) == 0 && was ("de"), "more there: that");
    ev_file (rd[1], 0);
    close (rd[1]);
    close (wr[1]);
    a_pipe (0);
    ev_file (rd[0], got);
    seen = 0;
    ev_every (2, feed);                                     /* (Every tick was as fast as a 1.8D board reads them:
                                                            ** a little behind, and the pipe fills, its writer the reader) */
    r = ev_run (EV_FOREVER);
    ok (r == 0 && total == 1200 && was ("."), "1200 bytes through a pipe, a timer's 100 at a time, and its end");
    for (i = 0; i < 3; ++i) {
        a_pipe (i);
        ev_file (rd[i], got);
        close (wr[i]);
    }
    r = ev_run (EV_FOREVER);
    ok (r == 0 && was ("..."), "three pipes' ends");
    for (i = 0; i < 3; ++i) {
        a_pipe (i);
        ev_file (rd[i], letters);
        write (wr[i], "123" + i, 1);
    }
    ev_run (0);
    ok (nlog == 3 && strchr (log_, '1') && strchr (log_, '2') && strchr (log_, '3'), "three pipes with something each: a turn each");
    nlog = log_[0] = 0;
    for (i = 0; i < 3; ++i) {
        ev_file (rd[i], 0);
        close (rd[i]);
        close (wr[i]);
    }
    ev_file (29, got);
    r = ev_run (EV_FOREVER);
    ok (r == 0 && was ("-"), "a file that isn't open: its function told, once");
    for (i = 0; i < EV_FILES; ++i) {
        r = ev_file (20 + i, got);
    }
    x = ev_file (29, got);
    ok (r == 0 && x == -1 && errno == ENOMEM, "a file more than there's room for: refused, ENOMEM");
    for (i = 0; i < EV_FILES; ++i) {
        ev_file (20 + i, 0);
    }

    /* The keys */
    ok (ev_keys (key) == 0, "the keys asked for");
    printf ("type abcq\n");
    r = ev_run (EV_FOREVER);
    ok (r == 1 && was ("abc"), "the keys, each as it's typed");
    ev_keys (0);
    ok (ev_run (EV_FOREVER) == 0, "no more keys: nothing to wait for");
    printf ("t_event: %s\n", fails ? "FAIL" : "PASS");
    return fails;
}
