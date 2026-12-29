/*
** event.h - waiting for several things at once: keys, files (a pipe, a device), times, and what the program signals
** itself.  A program says which function has what, then ev_run calls each as its event comes, one at a time, and sleeps
** in between (no CPU used).  The languages' events in C's way (docs/06-languages/c.md); FD_WAIT and READ_NOW, which
** it's made of, are hydrabase.h's hy_fd_wait and hy_read_now.
**
**   int main (void)
**   {
**       ev_keys (typed);                    void typed (int key) { if (key == 'q') ev_stop (); }
**       ev_every (HY_TICK_HZ, tick);        void tick (int timer) { ... }
**       ev_run (EV_FOREVER);
**   }
**
** Everything has its turn: the signals go in rounds (those there are now, in order), and between two, at a new tick, a
** timer whose time has come, then a key or a file.  So a function that signals itself again, to do its work a little
** at a time, keeps nothing else out.
*/

#ifndef _EVENT_H
#define _EVENT_H

#include <hydra.h>

#define EV_FILES            8           /* Files at most (the keys not among them); timers; signals waiting */
#define EV_TIMERS           8
#define EV_SIGNALS          16
#define EV_BUF              128         /* A file's bytes at a time */
#define EV_FOREVER          0xFFFF      /* ev_run's: no limit */
#define EV_MAX_TICKS        32767       /* The longest a timer (and ev_run's limit) can be: 163 seconds */

/* Each gives 0, or -1 when there's no room (or no console: errno); a timer, its number (1 on) or -1 */

int __fastcall__ ev_keys (void (*f) (int key));             /* f (key) at each key, raw, its code (hydra.h's CH_*); 0:
                                                            **   no more (the console as it was) */
int __fastcall__ ev_file (int fd, void (*f) (int fd, char* buf, int n));
                                                            /* f (fd, buf, n): n bytes have come from fd, in buf (EV_BUF
                                                            **   at most, gone after f); 0, its end, or -1, an error
                                                            **   (errno): the last time, fd is f's to close.  f 0: no
                                                            **   more */
int __fastcall__ ev_after (unsigned ticks, void (*f) (int timer));     /* f (timer) once, that long from now ... */
int __fastcall__ ev_every (unsigned ticks, void (*f) (int timer));     /*   or again and again: once for the turns a
                                                            **   slow program missed, and never later for it */
void __fastcall__ ev_cancel (int timer);                    /* That timer, no more (one that's gone: nothing) */
int __fastcall__ ev_signal (void (*f) (int data), int data);           /* f (data), after what's been signalled before */

int __fastcall__ ev_run (unsigned ticks);                   /* Called as they come, ticks at most (0: what's there now):
                                                            **   1, ev_stop's; 0, the time's over, or nothing more
                                                            **   can come */
void ev_stop (void);                                        /* The run ended, once this function's done */

#endif
