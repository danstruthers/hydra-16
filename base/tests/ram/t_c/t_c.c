/*
** t_c.c - the C library's core (sdk/c) on the base alone (tests/tests.js's cbase runs it on samples/tinyos, from a
** card): its arguments, printf (t_printf has more), scanf, stdio and files, errors, directories, the heap, the time,
** the environment, tasks and their exit statuses, semaphores, the namespace, a note as a signal, RAM banks, a bank program
** (t_ckid), a shared segment.  HydraOS's ctest and t_clib have more of each, there.
**   Each check prints "ok - " or "not ok - " and its name; the last line is "t_c: N failed", its exit status the count.
** Run as /sd/0/t_c a bc.  (t_c end: ends with a message; t_c exec: runs t_c end in its place.)
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <signal.h>
#include <time.h>
#include <dirent.h>
#include <sys/stat.h>
#include <hydra.h>
#include <bankprog.h>

#define SELF    "/sd/0/t_c"

extern int base_n;                                      /* (data.c's, t_ckid's too) */
static int failed;
static volatile unsigned char got;
#define MANY 40
static char* many[MANY + 3];

static void check (int good, const char* what)
{
    printf ("%s - %s", good ? "ok" : "not ok", what);
    if (!good) {
        printf (" (errno %d, _oserror $%02X)", errno, _oserror);
        ++failed;
    }
    printf ("\n");
}

static void interrupted (int sig)
{
    got = sig;
}

static void files (void)
{
    static char line[HY_PATH_MAX + 1];
    FILE* f;
    int fd, n;
    long l;
    struct stat st;
    DIR* dir;
    struct dirent* de;

    sprintf (line, "%5d|%-4u|%04X|%ld|%c|%.2s", -42, 7u, 0xBEEF, -100000L, 'x', "abc");
    check (strcmp (line, "  -42|7   |BEEF|-100000|x|ab") == 0, "sprintf");
    check (sscanf ("12 -70000 word", "%d %ld %s", &n, &l, line) == 3 && n == 12 && l == -70000L
           && strcmp (line, "word") == 0, "sscanf");

    f = fopen ("t.txt", "w");
    check (f != 0 && fprintf (f, "line one\nline %d\n", 2) == 16 && fclose (f) == 0, "fopen, fprintf, fclose");
    f = fopen ("t.txt", "r");
    check (f != 0 && fgets (line, sizeof line, f) != 0 && strcmp (line, "line one\n") == 0
           && fscanf (f, "line %d", &n) == 1 && n == 2, "fgets, fscanf");
    check (fseek (f, 5, SEEK_SET) == 0 && ftell (f) == 5 && fgetc (f) == 'o', "fseek, ftell, fgetc");
    fclose (f);
    f = fopen ("t.txt", "a");
    check (f != 0 && fputs ("three\n", f) >= 0 && fclose (f) == 0 && stat ("t.txt", &st) == 0 && st.st_size == 22,
           "append, stat");
    fd = open ("t.txt", O_RDONLY);
    check (fd >= 0 && lseek (fd, -6, SEEK_END) == 16 && read (fd, line, 5) == 5 && memcmp (line, "three", 5) == 0
           && fstat (fd, &st) == 0 && st.st_size == 22 && close (fd) == 0, "open, lseek, read, fstat, close");
    check (open ("t.txt", O_WRONLY | O_CREAT | O_EXCL) < 0 && errno == EEXIST, "O_EXCL: EEXIST");

    check (mkdir ("tdir", 0) == 0 && chdir ("tdir") == 0 && getcwd (line, sizeof line) != 0
           && strcmp (line, "/sd/0/tdir") == 0 && chdir ("..") == 0, "mkdir, chdir, getcwd");
    dir = opendir (".");
    n = 0;
    while (dir && (de = readdir (dir)) != 0) {
        if (strcmp (de->d_name, "tdir") == 0 && hy_dirstat (dir, &st) == 0 && S_ISDIR (st.st_mode)) {
            n |= 1;
        }
        if (strcmp (de->d_name, "t.txt") == 0) {
            n |= 2;
        }
    }
    check (dir != 0 && closedir (dir) == 0 && n == 3, "opendir, readdir, hy_dirstat");
    check (rename ("t.txt", "u.txt") == 0 && remove ("u.txt") == 0 && rmdir ("tdir") == 0, "rename, remove, rmdir");
    check (fopen ("nosuch", "r") == 0 && errno == ENOENT && _oserror == HY_E_NOENT
           && strcmp (_stroserror (_oserror), "not found") == 0, "errno, _oserror, _stroserror");
    check (isatty (1) && !isatty (9), "isatty");
}

static void tasks (void)
{
    static char* end[] = { "t_c", "end", 0 };
    static char* exec[] = { "t_c", "exec", 0 };
    char msg[HY_EXIT_MSG_MAX + 1];
    int i;
    struct stat st;

    i = hy_spawn (SELF, end, 0);
    check (i > 0 && hy_wait (i, msg) == 1 && strcmp (msg, "done") == 0, "hy_spawn, hy_wait, hy_exits");
    i = hy_spawn (SELF, exec, 0);
    check (i > 0 && hy_wait (i, msg) == 1 && strcmp (msg, "done") == 0, "hy_exec");
    check (hy_spawn ("/nosuch", end, 0) < 0 && errno == ENOENT, "hy_spawn: no such program");
    many[0] = "t_c";                                        /* (MANY arguments of 31 characters: 1286 bytes) */
    many[1] = "many";
    for (i = 2; i < MANY + 2; ++i) {
        many[i] = "an argument of 31 characters...";
    }
    i = hy_spawn (SELF, many, 0);
    check (i > 0 && hy_wait (i, msg) == 1 && strcmp (msg, "many done") == 0, "hy_spawn, a long list");
    many[1] = "exec";
    i = hy_spawn (SELF, many, 0);
    check (i > 0 && hy_wait (i, msg) == 1 && strcmp (msg, "many done") == 0, "hy_exec, a long list");
    for (i = 2; i < MANY + 2; ++i) {
        many[i] = "an argument of a hundred and three characters, forty of which are more than a program can be given ....";
    }
    check (hy_spawn (SELF, many, 0) < 0 && errno == ERANGE, "hy_spawn: too long a list");

    i = hy_sem_new (1, 0);
    check (i >= 0 && hy_sem_try (i) == 0 && hy_sem_try (i) < 0 && errno == EAGAIN && hy_sem_wait (i, 3) < 0
           && hy_sem_release (i) == 0 && hy_sem_acquire (i) == 0 && hy_sem_free (i) == 0, "semaphores");

    check (hy_bind ("/dev", "/ram", HY_MREPL) == 0 && stat ("/ram/null", &st) == 0 && hy_unmount (0, "/ram") == 0
           && stat ("/ram/null", &st) != 0, "hy_bind, hy_unmount");

    signal (SIGINT, interrupted);
    hy_note (hy_task (), HY_NOTE_INTERRUPT);
    for (i = 0; i < 10 && !got; ++i) {
        hy_yield ();
    }
    signal (SIGINT, SIG_DFL);
    check (got == SIGINT, "signal, hy_note");
}

static void times (void)
{
    unsigned start = hy_ticks ();
    clock_t c = clock ();

    hy_sleep_ticks (20);
    check ((unsigned) (hy_ticks () - start) >= 20 && clock () - c >= 20, "hy_ticks, hy_sleep_ticks, clock");
    check (time (0) >= 946684800L && time (0) - (time_t) hy_time () == 946684800L, "time, hy_time");
    check (setenv ("T_C", "one", 1) == 0 && strcmp (getenv ("T_C"), "one") == 0 && putenv ("T_C=two") == 0
           && strcmp (getenv ("T_C"), "two") == 0 && unsetenv ("T_C") == 0 && getenv ("T_C") == 0,
           "setenv, getenv, putenv, unsetenv");
}

static void memory (void)
{
    char* p = malloc (2000);
    char s[24];
    int i;
    struct bank_fn* h;

    check (p != 0 && memset (p, 0x5A, 2000) == p && p[1999] == 0x5A && malloc (40000u) == 0, "malloc, and too much");
    free (p);

    i = hy_banks_alloc (2);
    hy_bank (i);
    HY_BANK_WINDOW[0] = 0x11;
    hy_bank (i + 1);
    HY_BANK_WINDOW[0] = 0x22;
    hy_bank (i);
    check (i >= 0 && HY_BANK_WINDOW[0] == 0x11 && hy_banks_free (i, 2) == 0, "RAM banks");

    i = hy_seg_create (2);
    check (i >= 0 && hy_seg_map (i, 1) == HY_BANK_WINDOW, "hy_seg_create, hy_seg_map");
    HY_BANK_WINDOW[0] = 0x44;
    hy_seg_map (i, 0);
    HY_BANK_WINDOW[0] = 0x33;
    check (hy_seg_map (i, 1) != 0 && HY_BANK_WINDOW[0] == 0x44 && hy_seg_detach (i) == 0, "a segment's banks");

    check (bank_setup (SELF ".exp", 0x70, 16) == 0, "bank_setup");
    h = bank_fn (SELF "kid.bp", "sum");
    if (h == 0) {
        printf ("(bank_err %d, %s)\n", bank_err, bank_missing);
    }
    check (h != 0 && bank_call (h, int __fastcall__ (*) (int), 2) == base_n + 2, "a bank program called");
    h = bank_fn (SELF "kid.bp", "say");
    check (h != 0 && bank_call (h, int (*) (char*, const char*), s, "again") == 13
           && strcmp (s, "again, call 2") == 0, "its other entry, its data kept, printf in the program that called it");
}

/* Given MANY arguments after its first: "exec", EXEC of itself with "many" and them; "many", each one looked at, with the
** heap taken to its end and written, and the C stack used, both of which are below them */
static void many_args (char* argv[])
{
    unsigned char i;
    char* p;
    size_t n;

    if (strcmp (argv[1], "exec") == 0) {
        argv[1] = "many";
        hy_exec (SELF, argv);
        hy_exits ("no exec");
    }
    n = _heapmaxavail ();
    p = malloc (n);
    if (p == 0) {
        hy_exits ("no memory");
    }
    memset (p, 0xEE, n);
    for (i = 2; i < MANY + 2; ++i) {
        if (strcmp (argv[i], "an argument of 31 characters...") != 0) {
            hy_exits ("not its arguments");
        }
    }
    hy_exits (argv[i] == 0 ? "many done" : "no end");
}

int main (int argc, char* argv[])
{
    static char* end[] = { "t_c", "end", 0 };

    if (argc == 2 && strcmp (argv[1], "end") == 0) {
        hy_exits ("done");
    }
    if (argc == 2 && strcmp (argv[1], "exec") == 0) {
        hy_exec (SELF, end);
        return 99;
    }
    if (argc == MANY + 2) {
        many_args (argv);
    }
    check (argc == 3 && strcmp (argv[0], "t_c") == 0 && strcmp (argv[1], "a") == 0 && strcmp (argv[2], "bc") == 0,
           "arguments");
    check (chdir ("/sd/0") == 0, "(the card)");
    files ();
    tasks ();
    times ();
    memory ();
    printf ("t_c: %d failed\n", failed);
    return failed;
}
