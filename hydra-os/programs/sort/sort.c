/*
** sort.c - sort [-bfnru] [file ...]: the lines of the files (none: fd 0), in order (Plan 9's sort, its common
** flags): by their bytes; -n by the number each starts with (blanks, a sign, digits; none is 0), then by their
** bytes; -f with case folded; -b with leading blanks ignored; -r the other way round; -u the first of each run of
** equal lines alone.  The lines are held in the task's RAM banks (384K with three RAM modules), and a table of them in its
** memory (some 5,400 lines); more is "too big".  A line without an LF at the end gets one; a line longer than 254
** bytes is sorted in pieces.  Its status: none, 1 if a file couldn't be read, "too big", "usage".
**   A merge sort, bottom up: stable, n log n at worst (runs in order already are only copied), and no recursion (the
** 6502's stack is small).  A line starts at a multiple of 8 in its bank, so its place is two bytes: the bank (its number
** here) * 1024 + the offset / 8.  Of the two lines compared one is in a buffer, the other in the bank window.
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <hydra.h>

#define LINE_SIZE   256         /* A line: 255 bytes at most (with its LF), and the 0 after it */
#define BANK_SIZE   0x2000
#define BANKS       64          /* As many banks as a place can say */
#define SPARE       1200        /* The heap's bytes left for the files' buffers */

static unsigned* lines;         /* The lines' places, and the table they're merged into */
static unsigned* merged;
static unsigned n, room;
static unsigned char bank[BANKS], banks;
static unsigned used = BANK_SIZE;                       /* The last bank's bytes used */
static char held[LINE_SIZE];                            /* A line out of its bank */
static unsigned char bflag, fflag, nflag, rflag, uflag, failed;

static void usage (void)
{
    fputs ("usage: sort [-bfnru] [file ...]\n", stderr);
    hy_exits ("usage");
}

static void toobig (void)
{
    fputs ("sort: too big: out of memory\n", stderr);
    hy_exits ("too big");
}

static const char* why (void)
{
    return _oserror ? _stroserror (_oserror) : strerror (errno);
}

/* The line at place p, in the bank window */
static const char* __fastcall__ at (unsigned p)
{
    register unsigned char b = bank[(unsigned char) (p >> 8) >> 2];

    hy_bank (b);
    return (const char*) HY_BANK_WINDOW + ((p & 0x3FF) << 3);
}

/* The tables: half the heap each */
static void tables (void)
{
    size_t most = _heapmaxavail ();

    room = most > SPARE ? (most - SPARE) / (2 * sizeof (unsigned)) : 0;
    if (room == 0 || (lines = malloc (room * (2 * sizeof (unsigned)))) == 0) {
        toobig ();
    }
    merged = lines + room;
}

/* A line of len bytes, and its 0, into the banks */
static void keep (const char* line, unsigned len)
{
    int b;

    if (n == room) {
        toobig ();
    }
    if (used + len >= BANK_SIZE) {
        if (banks == BANKS || (b = hy_banks_alloc (1)) < 0) {
            toobig ();
        }
        bank[banks++] = b;
        used = 0;
    }
    lines[n] = ((unsigned) (banks - 1) << 10) | (used >> 3);
    memcpy ((char*) at (lines[n]), line, len + 1);
    ++n;
    used = (used + len + 8) & ~7;
}

/* The lines of f, into the table */
static void take (FILE* f, const char* name)
{
    static char line[LINE_SIZE];
    unsigned char len;

    while (fgets (line, sizeof line - 1, f)) {
        len = strlen (line);
        if (line[len - 1] != '\n') {
            line[len++] = '\n';
            line[len] = 0;
        }
        keep (line, len);
    }
    if (ferror (f)) {
        fprintf (stderr, "sort: %s: %s\n", name, why ());
        failed = 1;
    }
}

static const char* blanks (register const char* s)
{
    while (*s == ' ' || *s == '\t') {
        ++s;
    }
    return s;
}

/* Line a against b: < 0, 0 or > 0 (-r: the other way round) */
static int compare (const char* a, const char* b)
{
    long x, y;
    int r = 0;

    if (bflag) {
        a = blanks (a);
        b = blanks (b);
    }
    if (nflag) {
        x = strtol (a, 0, 10);
        y = strtol (b, 0, 10);
        r = x < y ? -1 : x > y;
    }
    if (r == 0) {
        r = fflag ? strcasecmp (a, b) : strcmp (a, b);
    }
    return rflag ? -r : r;
}

/* The line at place p, held */
static void __fastcall__ hold (unsigned p)
{
    strcpy (held, at (p));
}

/* The table sorted: runs of 1, 2, 4 ... merged, from one table into the other */
static void sort (void)
{
    unsigned* a = lines;
    unsigned* b = merged;
    unsigned* t;
    unsigned w, lo, mid, hi, x, y, k;

    for (w = 1; w < n; w *= 2) {
        for (lo = 0; lo < n; lo += 2 * w) {
            mid = n - lo > w ? lo + w : n;
            hi = n - lo > 2 * w ? lo + 2 * w : n;
            x = lo;
            y = mid;
            k = lo;
            if (y < hi) {
                hold (a[y - 1]);                        /* (In order already: the runs as they are) */
                if (compare (held, at (a[y])) > 0) {
                    hold (a[x]);
                    while (y < hi) {
                        if (compare (held, at (a[y])) > 0) {    /* (Equal: the first's first) */
                            b[k++] = a[y++];
                        } else {
                            b[k++] = a[x++];
                            if (x == mid) {
                                break;
                            }
                            hold (a[x]);
                        }
                    }
                }
            }
            while (x < mid) {
                b[k++] = a[x++];
            }
            while (y < hi) {
                b[k++] = a[y++];
            }
        }
        t = a;
        a = b;
        b = t;
    }
    lines = a;
}

int main (int argc, char* argv[])
{
    const char* p;
    FILE* f;
    unsigned i;
    int k;

    for (k = 1; k < argc && argv[k][0] == '-' && argv[k][1]; ++k) {
        if (strcmp (argv[k], "--") == 0) {
            ++k;
            break;
        }
        for (p = argv[k] + 1; *p; ++p) {
            switch (*p) {
            case 'b':   bflag = 1;  break;
            case 'f':   fflag = 1;  break;
            case 'n':   nflag = 1;  break;
            case 'r':   rflag = 1;  break;
            case 'u':   uflag = 1;  break;
            default:
                usage ();
            }
        }
    }
    tables ();
    if (k == argc) {
        take (stdin, "stdin");
    }
    for (; k < argc; ++k) {
        if ((f = fopen (argv[k], "r")) == 0) {
            fprintf (stderr, "sort: %s: %s\n", argv[k], why ());
            failed = 1;
            continue;
        }
        take (f, argv[k]);
        fclose (f);
    }
    sort ();
    for (i = 0; i < n; ++i) {
        if (uflag && i && compare (held, at (lines[i])) == 0) {
            hold (lines[i]);                            /* (Each against the one before it) */
            continue;
        }
        hold (lines[i]);
        fputs (held, stdout);
    }
    if (fflush (stdout) || ferror (stdout)) {
        if (_oserror != HY_E_PIPE) {        /* (A pipe whose reader has gone, as head does: not said) */
            fprintf (stderr, "sort: write error: %s\n", why ());
        }
        hy_exits ("write error");
    }
    return failed;
}
