/*
** sort.c - sort [-bfnru] [-k N[,M]] [-t C] [-o out] [file ...]: the lines of the files (none: fd 0), in order (Plan 9's sort, its common
** flags): by their bytes; -n by the number each starts with (blanks, a sign, digits; none is 0), then by their
** bytes; -f with case folded; -b with leading blanks ignored; -r the other way round; -u the first of each run of
** equal lines alone; -k by field N of each (to the line's end; N,M: to field M's), the lines with the same one by all
** of them (with -u, the first of those alone); fields are apart by blanks, or by the character C (-t); -o into the file
** out, once they're all read (it may be one of them).  The lines are held in the task's RAM banks (384K with three RAM modules), and a table of them in its
** memory (some 5,300 lines); more is "too big".  A line without an LF at the end gets one; a line longer than 254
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
static unsigned char key1, key2;                        /* -k's fields (0: not given) ... */
static char apart;                                      /*   and -t's character (0: blanks) */
static char* keys;                                      /* Two lines' (room for them only with a -k: the tables need it) */

static void usage (void)
{
    fputs ("usage: sort [-bfnru] [-k N[,M]] [-t C] [-o out] [file ...]\n", stderr);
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

/* Past field s is at the start of, to what ends it */
static const char* field (register const char* s)
{
    register char c;

    while ((c = *s) != '\n' && c && (apart ? c != apart : c != ' ' && c != '\t')) {
        ++s;
    }
    return s;
}

/* The key of line s, made a string at to */
static void key (const char* s, char* to)
{
    const char* e;
    unsigned char k;

    if (!apart) {
        s = blanks (s);
    }
    for (k = 1; k < key1; ++k) {
        s = field (s);
        if (!apart) {
            s = blanks (s);
        } else if (*s == apart) {
            ++s;
        }
    }
    e = s;
    if (key2) {
        for (; k <= key2; ++k) {
            e = field (e);
            if (k < key2) {
                if (!apart) {
                    e = blanks (e);
                } else if (*e == apart) {
                    ++e;
                }
            }
        }
        memcpy (to, s, e - s);
        to[e - s] = 0;
    } else {
        strcpy (to, s);
    }
}

static int whole (const char* a, const char* b);

/* Line a against b: < 0, 0 or > 0 (-r: the other way round) */
static int compare (const char* a, const char* b)
{
    int r;

    if (key1) {
        key (a, keys);
        key (b, keys + LINE_SIZE);
        r = whole (keys, keys + LINE_SIZE);
        if (r || uflag) {
            return r;
        }
        r = strcmp (a, b);
        return rflag ? -r : r;
    }
    return whole (a, b);
}

/* The same, of all of each: lines, or keys */
static int whole (const char* a, const char* b)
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

/* -k's "N" or "N,M" */
static void fields (const char* s)
{
    char* e;
    unsigned long n, m = 0;

    n = strtoul (s, &e, 10);
    if (*e == ',') {
        m = strtoul (e + 1, &e, 10);
        if (m < n || m > 99) {
            usage ();
        }
    }
    if (*e || n == 0 || n > 99) {
        usage ();
    }
    key1 = n;
    key2 = m;
}

int main (int argc, char* argv[])
{
    const char* p;
    const char* out = 0;
    const char* what;
    char c;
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
            case 'k':                                   /* (What it takes: the rest of this one, or the next) */
            case 'o':
            case 't':
                c = *p;
                what = p + 1;
                if (*what == 0) {
                    if (++k >= argc) {
                        usage ();
                    }
                    what = argv[k];
                }
                p = "x";                                /* (No more flags in it) */
                if (c == 'k') {
                    fields (what);
                } else if (c == 'o') {
                    out = what;
                } else if (what[0] == 0 || what[1]) {
                    usage ();
                } else {
                    apart = what[0];
                }
                break;
            default:
                usage ();
            }
        }
    }
    if (key1 && (keys = malloc (2 * LINE_SIZE)) == 0) {
        toobig ();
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
    if (out && freopen (out, "w", stdout) == 0) {
        fprintf (stderr, "sort: %s: %s\n", out, why ());
        return 1;
    }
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
    if (out && fclose (stdout)) {
        fprintf (stderr, "sort: %s: %s\n", out, why ());
        return 1;
    }
    return failed;
}
