/*
** hydrabase.h - the Hydra-16's own calls and constants for C programs (cc65 -t none, with hydra.lib and hydra.cfg: the
** C target, README.md), which hydra.h includes: include that one.  The standard library works on the Hydra's files and
** devices, in the manner of Plan 9: stdio (fds 0-2 are stdin, stdout and stderr, as the program's shell gives them),
** open, read, write, lseek, stat and fstat, directories (dirent.h: stat records, no text to take apart), the
** environment (getenv, putenv, setenv, unsetenv), exit statuses (exit and main's value; hy_exits for a message:
** hy_wait's), clock and sleep, signal (SIGINT: the interrupt note, Ctrl-C), and malloc.
**   A failed call sets errno (cc65's: _oserror has the kernel's own code, HY_E_*; strerror and _stroserror say
** them) and returns -1.  hydracalls.h (made from the specification) has every call, error code and constant, each
** with HY_ before its name; hy_call makes any call.
*/

#ifndef _HYDRABASE_H
#define _HYDRABASE_H

#include <hydracalls.h>
#include <time.h>
#include <dirent.h>
#include <sys/stat.h>

/* ---- Any call: by its address (HY_NAME), its registers in and out.  0, or the error code (and _oserror, errno) */

struct hy_regs {
    unsigned char   a, x, y;            /* .A, .X, .Y */
    unsigned        r[4];               /* r0-r3 */
};

int __fastcall__ hy_call (unsigned call, struct hy_regs* regs);

/* ---- Files and directories */

#define O_COMPRESS          0x100       /* open's, with fcntl.h's (and a z in fopen's mode): a file made or emptied is
                                        **   compressed; a device's, a pipe's, bytes are packed and unpacked.  (Not
                                        **   HY_O_COMPRESS, OPEN's own: $20 is O_TRUNC here) */

#define S_IFDIR             0x80        /* st_mode: a directory (with cc65's S_IREAD and S_IWRITE) */
#define S_ISDIR(m)          ((m) & S_IFDIR)

int __fastcall__ fstat (int fd, struct stat* st);
int __fastcall__ hy_dirstat (DIR* dir, struct stat* st);    /* readdir's last entry, whole */
int __fastcall__ isatty (int fd);                           /* fd: a console (#c's cons)? */
int __fastcall__ hy_fd2path (int fd, char* buf);            /* The name fd was opened by (HY_PATH_MAX + 1 bytes) */

/* ---- The environment (rc's variables: getenv and putenv are stdlib.h's) */

int __fastcall__ setenv (const char* name, const char* value, int overwrite);
int __fastcall__ unsetenv (const char* name);

/* ---- The clock, the tick, sleeping */

unsigned long hy_time (void);                               /* The clock: seconds since 2000-01-01 (time(): since
                                                            **   1970); /dev/time sets it */

#ifndef CLOCKS_PER_SEC
#define CLOCKS_PER_SEC      HY_TICK_HZ  /* clock(): the ticks since the program started */
#endif

unsigned hy_ticks (void);                                   /* The tick count (it wraps after about 5.5 minutes) */
int __fastcall__ hy_sleep_ticks (unsigned ticks);           /* Up to 32767 ticks; a note ends it sooner (-1) */
int __fastcall__ hy_sleep_until (unsigned tick);            /* Till the tick count is tick (at most 32767 ahead;
                                                            **   one passed: at once), for steady timing */
void hy_yield (void);                                       /* Let the other tasks run */

/* Waiting for several files at once, and a time (docs/03-base/files.md; HydraOS's event.h is made on these) */

struct hy_waitlist {
    unsigned char   n;                  /* How many files, 0-16 ... */
    struct {
        unsigned char   fd;             /*   and for each its fd, and its server's event count as last seen */
        unsigned char   count;
    } f[16];
};

int __fastcall__ hy_fd_wait (struct hy_waitlist* list, unsigned ticks);     /* Wait till something has happened at one
                                                            **   of their servers since those counts: 1, the new
                                                            **   ones in list; 0: ticks went by (0: only look;
                                                            **   0xFFFF: no limit); -1 (EINTR: a note).  Look (for
                                                            **   the counts), read each till it's EAGAIN, wait */
int __fastcall__ hy_read_now (int fd, void* buf, unsigned n);  /* read(), of what's there now: -1, EAGAIN, if there's
                                                            **   nothing yet; 0: the end */
unsigned char __fastcall__ hy_speed (unsigned char speed);  /* This task's speed, HY_SPEED_FAST or HY_SPEED_SLOW (or
                                                            **   HY_SPEED_ASK: unchanged): what it was, to put back.
                                                            **   What it starts has its speed.  A 1.8D board's is
                                                            **   always slow (3.58 MHz) */

/* ---- Tasks and exit statuses (Plan 9's: a code, 0 for success, and a message) */

unsigned char hy_task (void);                               /* This task (1-15) */
int __fastcall__ hy_spawn (const char* path, char* const* argv, unsigned char flags);
                                                            /* A program (its path through the namespace: /bin/ls)
                                                            **   in a new task, argv its arguments (NULL-ended;
                                                            **   argv[0] isn't one: the name), flags HY_SPAWN_*:
                                                            **   its task (then hy_wait), or -1 (errno ERANGE:
                                                            **   the arguments too long, HY_ARGS_LONG bytes in all
                                                            **   at most, one more for each and one) */
int __fastcall__ hy_exec (const char* path, char* const* argv);
                                                            /* A program run in this task, in this one's place
                                                            **   (Plan 9's exec), argv as hy_spawn's: its fds, its
                                                            **   directory, namespace and environment are this
                                                            **   one's, and its status is what this one's parent
                                                            **   waits for.  Back only if it fails: -1 */
int __fastcall__ hy_wait (int task, char* msg);             /* Wait for a task this one started to end (-1: any):
                                                            **   its exit code (0-255), its message into msg
                                                            **   (HY_EXIT_MSG_MAX + 1 bytes; NULL: not wanted) */
void __fastcall__ hy_exits (const char* msg);               /* End with a message (Plan 9's exits): NULL or "" is
                                                            **   success (0), anything else 1 and the message */
int __fastcall__ hy_note (int task, unsigned char note);    /* A note (HY_NOTE_*) to a task (HY_NOTE_GROUP |
                                                            **   a group: its tasks) */
unsigned char hy_parent (void);                             /* The task that started this one (0xFF: none) */
int __fastcall__ hy_taskfore (unsigned char task, unsigned char on);   /* Task (this one, or one it started) in
                                                            **   the foreground (on 1) or not (0): TASKFORE, the
                                                            **   scheduler's first pick: 0, or -1 */

/* ---- Semaphores: every task's, by number; a mutex (HY_SEM_MUTEX) is given back only by the task that took it */

int __fastcall__ hy_sem_new (unsigned char count, unsigned char flags);  /* One: its number, or -1 */
int __fastcall__ hy_sem_acquire (unsigned char sem);        /* Take one, waiting till there's one (a note ends
                                                            **   the wait: -1, EINTR) */
int __fastcall__ hy_sem_try (unsigned char sem);            /* Take one if there's one (none: -1, EAGAIN) */
int __fastcall__ hy_sem_wait (unsigned char sem, unsigned char ticks);  /* Take one, waiting ticks at most (the
                                                            **   time come with none: -1, EAGAIN; a note: EINTR) */
int __fastcall__ hy_sem_release (unsigned char sem);        /* Give one back: to the next that waits, if any */
int __fastcall__ hy_sem_free (unsigned char sem);           /* Free it (its waiters' waits end: -1) */

/* ---- The namespace, Plan 9's: a bind or mount with no flags replaces what's at old; HY_MBEFORE and HY_MAFTER
** add to old's union, before or after its members; HY_MCREATE: a file made in the union is made in it; HY_MCOMPRESS:
** what's opened by a name there is opened with O_COMPRESS */

int __fastcall__ hy_bind (const char* new, const char* old, unsigned char flags);
int __fastcall__ hy_mount (char dev, const char* spec, const char* old, unsigned char flags);  /* '#dev' and spec */
int __fastcall__ hy_unmount (const char* new, const char* old);     /* old's member new (NULL: all of old's) */

/* ---- RAM banks: the task's own, 8K each, at HY_BANK_WINDOW ($8000-$9FFF) when selected (hy_bank).  (cc65 2.19's
** optimizer has been seen to drop the index of hy_bank (a[i]), selecting the wrong bank: edit selects its banks with
** a function of its own, programs/edit/blocks.s's setbank) */

#define HY_BANK_WINDOW      ((unsigned char*) 0x8000)
#define hy_bank(b)          (*(volatile unsigned char*) 0 = (b))    /* (Its bank register, $00) */

unsigned char hy_banks (void);                              /* The banks it has (16 a RAM module) */
int __fastcall__ hy_banks_alloc (unsigned char n);          /* n of them, in a run: the first, or -1 */
int __fastcall__ hy_banks_free (unsigned char first, unsigned char n);

/* ---- Shared segments: shared RAM banks (8K each) that several tasks attach to, by number (pass it to the others,
** say as an argument).  hy_seg_map selects one of its banks at HY_BANK_WINDOW (the U register, then the bank
** register: a task's own, kept across task switches).  The last task attached to go frees it */

int __fastcall__ hy_seg_create (unsigned char banks);       /* One of banks banks (1-128), this task attached: its
                                                            **   number, or -1 */
int __fastcall__ hy_seg_attach (unsigned char seg);         /* Attach this task to one */
int __fastcall__ hy_seg_detach (unsigned char seg);
unsigned char* __fastcall__ hy_seg_map (unsigned char seg, unsigned char bank);
                                                            /* Its bank (0 on) at HY_BANK_WINDOW: the window, or
                                                            **   NULL (this task isn't attached; no such bank) */

/* ---- Errors */

const char* __fastcall__ hy_errstr (unsigned char code);    /* An error code's text (ERRSTR) */

#endif
