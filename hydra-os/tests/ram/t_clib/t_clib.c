/*
** t_clib.c - the C library at its edges, the clib suite's (tests/suites/clib.js; ctest has the usual ways).  Its
** first argument says which:
**   args ...    how many arguments, and the last
**   files       open's O_EXCL and O_APPEND, rename, a full table of FILEs, freopen (in /ram)
**   close NAME  a file written and closed, with close and with fclose: what each gave, and that its fd is free (on a
**               disk that takes no writes by then: -1 each, errno the disk's)
**   bye N       N functions given to atexit, each printing a line; and main's own line, still in stdout's buffer
**   note        a signal handler that makes calls of its own, while main makes them (note's child: noter N [TICKS]:
**               N interrupts to its parent, after so long)
**   out         lines printed while signals come (as note)
**   in          a line read, Ctrl-C (caught), a line read
**   sys         system, a signal coming as its command runs
**   none        a FILE* of 0 (fopen's, for a file that isn't there) given to all of stdio: an error from each, no harm
**   mine        a putchar of its own: its calls are to it, and printf goes on as ever
**   heap        the heap used up, in blocks: each kept, and the C stack's room not in it
**   num         signals while main works with the numbers (their library's bank at $A000), and a handler that prints
**   abort       abort: the library ends the program
** The build links it with the C library's copy in the paged ROM too (obj/clib/rom), and the tests run both.
** "ok - " or "not ok - " a check, as ctest's.
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <signal.h>
#include <sys/stat.h>
#include <hydra.h>
#include <num.h>

#define ROM_BANK        (*(volatile unsigned char*) 1)      /* $01: the task's paged ROM bank */

static unsigned char failed;
static char line[80];
static volatile unsigned notes, other;
static unsigned char home;              /* (ROM_BANK as main has it) */
static unsigned mine;

static void check (int good, const char* what)
{
    printf ("%s - %s", good ? "ok" : "not ok", what);
    if (!good) {
        printf (" (errno %d, _oserror $%02X)", errno, _oserror);
        ++failed;
    }
    printf ("\n");
}

/* A file with s in it */
static void put (const char* name, const char* s)
{
    int fd = open (name, O_WRONLY | O_CREAT | O_TRUNC);

    write (fd, s, strlen (s));
    close (fd);
}

/* Is what's in the file s? */
static unsigned char has (const char* name, const char* s)
{
    int fd = open (name, O_RDONLY), n;

    if (fd < 0) {
        return 0;
    }
    n = read (fd, line, sizeof line - 1);
    close (fd);
    line[n < 0 ? 0 : n] = 0;
    return strcmp (line, s) == 0;
}

static void files (void)
{
    FILE* f[FOPEN_MAX + 2];
    FILE* g;
    int fd, fd2, r;
    unsigned char i, n;

    chdir ("/ram");
    mkdir ("d");
    put ("a", "0123456789");

    /* O_EXCL */
    fd = open ("a", O_WRONLY | O_CREAT | O_EXCL | O_TRUNC);
    check (fd < 0 && errno == EEXIST, "O_EXCL: a file there, refused");
    check (has ("a", "0123456789"), "O_EXCL: the file as it was");
    fd = open ("d", O_RDWR | O_CREAT | O_EXCL);
    check (fd < 0 && errno == EEXIST, "O_EXCL: a directory there, refused");
    fd = open ("new", O_WRONLY | O_CREAT | O_EXCL | O_TRUNC);
    check (fd >= 0 && write (fd, "n", 1) == 1 && close (fd) == 0 && has ("new", "n"), "O_EXCL: a new one, made");

    /* rename */
    put ("a", "0123456789");
    r = rename ("/ram/a", "/ram/d/c");
    check (r < 0 && errno == EINVAL && has ("a", "0123456789") && !has ("c", "0123456789"),
           "rename to another directory: refused, nothing changed");
    r = rename ("a", "d/a");
    check (r < 0 && has ("a", "0123456789"), "rename to another, relative: refused");
    check (rename ("a", "/ram/b") == 0 && has ("b", "0123456789"), "rename: its own directory by its whole name");
    check (rename ("/ram/d/../b", "a") == 0 && has ("a", "0123456789"), "rename: its own directory, .. in it");
    check (rename ("a", "a234567890123456789012345678901x") < 0 && has ("a", "0123456789"),
           "rename: a name too long, refused");
    check (rename ("d", "e") == 0 && rename ("e/", "d") < 0 && rename ("e", "d") == 0, "rename: a directory");
    check (rename ("a", "d/") < 0 && has ("a", "0123456789"), "rename: no new name, refused");

    /* O_APPEND */
    put ("a", "0123456789");
    g = fopen ("a", "a+");
    check (ftell (g) == 10, "a+: open at the end");
    fseek (g, 0, SEEK_SET);
    n = fgetc (g);
    fseek (g, 0, SEEK_CUR);
    fputc ('X', g);
    check (n == '0' && ftell (g) == 11, "a+: ftell, what's waiting at the end");
    fclose (g);
    check (has ("a", "0123456789X"), "a+: a write after a seek, at the end");
    fd = open ("a", O_WRONLY | O_APPEND);
    fd2 = open ("a", O_WRONLY | O_APPEND);
    write (fd, "AAA", 3);
    write (fd2, "BBB", 3);
    write (fd, "CC", 2);
    close (fd);
    close (fd2);
    check (has ("a", "0123456789XAAABBBCC"), "O_APPEND: two writers");
    fd = open ("a", O_WRONLY);                          /* (An append's fd, used again) */
    write (fd, "ab", 2);
    close (fd);
    check (has ("a", "ab23456789XAAABBBCC"), "O_APPEND: only the fd opened so");
    fd = open ("/dev/null", O_WRONLY | O_APPEND);
    check (write (fd, "n", 1) == 1 && close (fd) == 0, "O_APPEND: a device");

    /* The table of FILEs full */
    fd = 1111;
    r = 2222;
    for (i = 0; i < FOPEN_MAX + 2; ++i) {
        f[i] = fopen ("a", "r");
        if (!f[i]) {
            break;
        }
    }
    check (i == FOPEN_MAX - 3 && errno == EMFILE && fd == 1111 && r == 2222, "fopen: the table full, main's variables as they were");
    while (i) {
        fclose (f[--i]);
    }

    /* A FILE whose close fails is free all the same (its fd closed under it) */
    g = fopen ("a", "r");
    close (fileno (g));
    check (fclose (g) == EOF && fclose (g) == EOF && errno == EINVAL, "fclose: the close failed, the FILE closed");
    g = fopen ("a", "r");
    close (fileno (g));
    g = freopen ("b2", "w", g);
    check (g && fputs ("two", g) >= 0 && fclose (g) == 0 && has ("b2", "two"), "freopen: the close failed, the new file open");
}

static void closes (const char* name)
{
    int fd = open (name, O_WRONLY | O_CREAT | O_TRUNC), w, r;
    FILE* f;

    w = write (fd, "0123456789", 10);
    errno = 0;
    r = close (fd);
    printf ("write %d, close %d, errno %d, closed %d\n", w, r, errno, close (fd) < 0 && errno == EBADF);
    f = fopen (name, "w");
    w = f ? fputs ("0123456789", f) : -1;
    errno = 0;
    r = f ? fclose (f) : 0;
    printf ("fputs %d, fclose %d, errno %d, closed %d\n", w, r, errno, f && fclose (f) == EOF && errno == EINVAL);
}

static void none (void)
{
    FILE* g = fopen ("/ram/nosuch", "r");

    check (g == 0 && errno == ENOENT, "fopen: no such file");
    check (fgetc (g) == EOF && fgets (line, sizeof line, g) == 0 && fread (line, 1, 5, g) == 0, "read from");
    check (fputc ('x', g) == EOF && fputs ("x", g) == EOF && fwrite ("x", 1, 1, g) == 0, "written to");
    check (fprintf (g, "%d", 12) < 0, "fprintf");
    check (ungetc ('x', g) == EOF, "ungetc");
    check (feof (g) == 0 && ferror (g) == 0 && fileno (g) < 0, "feof, ferror, fileno");
    clearerr (g);
    check (fseek (g, 0, SEEK_SET) < 0 && ftell (g) < 0, "fseek, ftell");
    check (freopen ("/ram/nosuch", "r", g) == 0, "freopen");
    errno = 0;
    check (fclose (g) == EOF && errno == EINVAL, "fclose");
    check (ROM_BANK == home, "its paged ROM bank as it was");
}

/* The program's own putchar, in place of the library's */
int __fastcall__ putchar (int c)
{
    ++mine;
    return fputc (c, stdout);
}

static void heap (void)
{
    unsigned* first = 0;
    unsigned* p;
    unsigned n = 0, wrong = 0, i;
    char here;

    while ((p = malloc (500)) != 0) {           /* (Each: the one before it, then its number) */
        if ((char*) p + 500 > &here - 1024) {
            ++wrong;
        }
        for (i = 1; i < 250; ++i) {
            p[i] = n;
        }
        p[0] = (unsigned) first;
        first = p;
        ++n;
    }
    printf ("heap: %s", n > 10 ? "used up" : "too small");
    while (first) {
        --n;
        for (i = 1; i < 250; ++i) {
            if (first[i] != n) {
                ++wrong;
            }
        }
        p = first;
        first = (unsigned*) p[0];
        free (p);
    }
    printf (", %u wrong\n", wrong);
}

static void bye (void)
{
    printf ("bye\n");
}

static void noted (int sig)
{
    static unsigned char m;

    (void) sig;
    ++notes;
    m = hy_ticks ();
    hy_sem_try (0xFF);                                  /* (One that fails: errno, _oserror) */
    write (-1, &m, 1);
}

static int noter (const char* n, const char* ticks);

/* num's: it prints (main isn't in stdio meanwhile), and says when the bank there isn't main's */
static void printed (int sig)
{
    ++notes;
    if (ROM_BANK != home) {
        ++other;
    }
    sprintf (line, "%u %s %d", notes, "signals", sig);
    if (atoi (line) != notes || strstr (line, " signals ") == 0) {
        ++failed;
    }
}

static void numbers (void)
{
    static num_t a[40], b[40], c[90], d[90];
    unsigned i, wrong = 0;
    int t;

    num_parse (a, sizeof a, "123456789012345678901234567890/7", 0, 0);
    num_parse (b, sizeof b, "98765432109876543210/11", 0, 0);
    t = noter ("150", "0");
    signal (SIGINT, printed);
    for (i = 0; i < 60 || (notes < 150 && i < 2000); ++i) {
        num_mul (c, sizeof c, a, b);
        num_div (d, sizeof d, c, b);
        if (num_cmp (d, a) != 0) {
            ++wrong;
        }
    }
    hy_wait (t, 0);
    printf ("num: %u wrong, %u of the handler's; %s; %s\n", wrong, failed, notes >= 100 ? "signals" : "few signals",
            other > 50 ? "in the numbers' bank" : other ? "some in the numbers' bank" : "in main's bank");
}

/* n interrupts to this task, from another (noter), ticks from now */
static int noter (const char* n, const char* ticks)
{
    static char* argv[5] = { "t_clib", "noter" };

    argv[2] = (char*) n;
    argv[3] = (char*) ticks;
    signal (SIGINT, noted);
    return hy_spawn ("/ram/t_clib", argv, 0);
}

int main (int argc, char* argv[])
{
    const char* what = argc > 1 ? argv[1] : "";
    unsigned i, wrong = 0;
    unsigned char me = hy_task (), sem;
    int t, c;

    home = ROM_BANK;
    if (!strcmp (what, "args")) {
        printf ("argc %d, the last %s, NULL %d\n", argc, argv[argc - 1], argv[argc] == 0);
    } else if (!strcmp (what, "files")) {
        files ();
        printf ("files: %u failed\n", failed);
    } else if (!strcmp (what, "close")) {
        closes (argv[2]);
    } else if (!strcmp (what, "bye")) {
        for (i = atoi (argv[2]); i; --i) {
            if (atexit (bye)) {
                ++wrong;
            }
        }
        printf ("main, %u refused\n", wrong);
    } else if (!strcmp (what, "noter")) {
        hy_sleep_ticks (atoi (argv[3]));
        for (i = atoi (argv[2]); i; --i) {
            hy_note (hy_parent (), HY_NOTE_INTERRUPT);
            hy_yield ();
        }
    } else if (!strcmp (what, "note")) {
        sem = hy_sem_new (0, 0);
        t = noter ("400", "0");
        while (notes < 300) {
            errno = 0;
            if (hy_task () != me) {
                ++wrong;
            }
            if (hy_sem_wait (sem, 0) != -1 || _oserror != HY_E_AGAIN || errno != EAGAIN) {
                ++wrong;
            }
        }
        hy_wait (t, 0);
        printf ("note: %u wrong\n", wrong);
    } else if (!strcmp (what, "out")) {
        t = noter ("100", "0");
        for (i = 1; i <= 100; ++i) {
            printf ("%u a line of the output\n", i);
        }
        fprintf (stderr, "out: ferror %d, notes %d\n", ferror (stdout), notes > 0);
        signal (SIGINT, SIG_IGN);
        hy_wait (t, 0);
    } else if (!strcmp (what, "sys")) {
        t = noter ("1", "150");
        c = system ("sleep 2; exit 3");
        printf ("sys: %d, notes %u\n", c, notes);
        hy_wait (t, 0);
    } else if (!strcmp (what, "none")) {
        none ();
        printf ("none: %u failed\n", failed);
    } else if (!strcmp (what, "mine")) {
        putchar ('x');
        putchar ('\n');
        printf ("mine: %u\n", mine);
    } else if (!strcmp (what, "heap")) {
        heap ();
    } else if (!strcmp (what, "num")) {
        numbers ();
    } else if (!strcmp (what, "abort")) {
        atexit (bye);
        abort ();
    } else if (!strcmp (what, "in")) {
        signal (SIGINT, noted);
        printf ("[%d]", getchar ());
        while (getchar () != '\n') {
        }
        errno = 0;
        printf ("ready\n");
        c = getchar ();
        printf ("%d, EINTR %d, ferror %d, feof %d\n", c, errno == EINTR, ferror (stdin), feof (stdin));
        printf ("%s", fgets (line, sizeof line, stdin) ? line : "none\n");
    }
    return failed;
}
