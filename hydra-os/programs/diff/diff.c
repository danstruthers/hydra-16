/*
** diff.c - diff [-bqr] file1 file2: what changes file1 into file2, line by line, as Unix's diff says it:
**   5,6c5       lines 5 and 6 of file1 changed into line 5 of file2: file1's after "< ", ---, file2's after "> "
**   8a8,9       after line 8 of file1, lines 8 and 9 of file2 added        3d2     line 3 of file1 deleted
** One of the two a directory: the file in it with the other's name.  -r: two directories, file by file and all that's in
** them ("diff a/x b/x" before what differs; "Only in a: x").  -b: spaces and tabs count as one space, and none at a
** line's end.  -q: only that they differ ("a b differ"), as for files that aren't text (a 0 byte in them).  Its status:
** none if they're the same, "differ" if they aren't, 1 if one couldn't be read; "too big"; "usage".
**   The lines up to the first that differs are only read.  Each line after it is a number of 16 bits, in RAM banks; the
** ones at the end that are the same in both are left out; and the shortest way between what's left is Myers's, from both
** its ends at once (a middle found, and each half in turn).  Lines that count as the same are compared as they're gone
** past, so two that only have the same number are said to differ.
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <hydra.h>

#define NUMS        ((unsigned*) HY_BANK_WINDOW)
#define BANK_NUMS   4096        /* A bank's numbers */
#define BANKS       4           /* A file's banks: 16,384 lines from the first that differs */
#define BUF         512         /* A file's buffer */
#define COST_MAX    100         /* So many lines differ, on the way to a middle: any that's got far will do */
#define BOXES_MAX   20          /* Halves still to be done */
#define DEPTH_MAX   8           /* -r: directories in one another (one open for each) */

struct file {
    int             fd;
    const char*     name;
    unsigned long   at;         /* Its buffer: where in the file it's from ... */
    unsigned        got;        /*   the bytes in it ... */
    unsigned        left;       /*   those not read yet ... */
    char*           p;          /*   and where they are */
    unsigned long   lineat;     /* Where the line being read starts: its buffer's place ... */
    unsigned        lineoff;    /*   and it in there */
    unsigned        lines;      /* Its lines from the first that differs ... */
    unsigned        mid;        /*   those before the ones that are the same at the end ... */
    int             bank;       /*   and their numbers' first bank */
    char            buf[BUF];
    unsigned char   changed[BANK_NUMS / 8 + 1];     /* A bit for each line up to mid: it's changed */
};

static struct file one, two;
static int midbank;             /* The bank with both's numbers up to mid: one's, then two's */
static unsigned* xs;            /*   (them) */
static unsigned* ys;
static unsigned before;         /* The lines before the first that differs */
static unsigned char bflag, qflag, rflag, failed, differ;
static unsigned char all;       /* <> 0: every line up to mid is changed */

static char path1[HY_PATH_MAX + 1], path2[HY_PATH_MAX + 1];

/* lines.s's: it says what they are */
extern char* ln_p;
extern char* ln_q;
extern unsigned ln_n, ln_h;
extern unsigned char ln_b, ln_binary;
#pragma zpsym ("ln_p")
#pragma zpsym ("ln_q")
#pragma zpsym ("ln_n")
#pragma zpsym ("ln_h")
#pragma zpsym ("ln_b")
#pragma zpsym ("ln_binary")
void ln_table (void);
unsigned char ln_num (void);
unsigned char ln_cmp (void);

static void usage (void)
{
    fputs ("usage: diff [-bqr] file1 file2\n", stderr);
    hy_exits ("usage");
}

static void say (const char* a, const char* b)
{
    fflush (stdout);
    fprintf (stderr, "diff: %s: %s\n", a, b);
}

static void cant (const char* name)
{
    say (name, _oserror ? _stroserror (_oserror) : strerror (errno));
    failed = 1;
}

static void stop (const char* what)
{
    fflush (stdout);
    fprintf (stderr, "diff: %s\n", what);
    hy_exits (what);
}

/* ---- Reading */

#pragma static-locals (push, on)

/* f's next bytes.  OUT: 0: there are none */
static unsigned char fill (register struct file* f)
{
    int n;

    f->at += f->got;
    if ((n = read (f->fd, f->buf, BUF)) < 0) {
        cant (f->name);
        n = 0;
    }
    f->got = f->left = n;
    f->p = f->buf;
    return n != 0;
}

#define ENDED(f)    ((f)->left == 0 && !fill (f))

/* A line starts here */
static void start (register struct file* f)
{
    f->lineat = f->at;
    f->lineoff = f->p - f->buf;
}

/* Back to the line's start */
static void again (register struct file* f)
{
    if (f->lineat != f->at) {
        lseek (f->fd, f->lineat, SEEK_SET);
        f->at = f->lineat;
        f->got = 0;
        fill (f);
    }
    f->p = f->buf + f->lineoff;
    f->left = f->got - f->lineoff;
}

/* f's next character as -b compares it: spaces and tabs one space, and none at a line's end; the file's end is a line's */
static char get (register struct file* f)
{
    char c = ' ';
    unsigned char blank = 0;

    while (!ENDED (f)) {
        c = *f->p;
        if (c != ' ' && c != '\t') {
            if (blank && c != '\n') {
                return ' ';
            }
            ++f->p;
            --f->left;
            return c;
        }
        blank = 1;
        ++f->p;
        --f->left;
    }
    return '\n';
}

/* Are the two's next lines the same?  Both read past them, if they are */
static unsigned char sameline (void)
{
    unsigned n;
    unsigned char r;
    char c;

    if (bflag) {
        do {
            if ((c = get (&one)) != get (&two)) {
                return 0;
            }
        } while (c != '\n');
        return 1;
    }
    for (;;) {
        r = ENDED (&one);
        if (ENDED (&two)) {
            return r;                                   /* (Both ended: a last line without a new line) */
        }
        if (r) {
            return 0;
        }
        n = one.left < two.left ? one.left : two.left;
        ln_p = one.p;
        ln_q = two.p;
        ln_n = n;
        if ((r = ln_cmp ()) == 2) {
            return 0;
        }
        n -= ln_n;
        one.p += n;
        one.left -= n;
        two.p += n;
        two.left -= n;
        if (r) {
            return 1;
        }
    }
}

/* The lines from here on, a number each, into f's banks (to a 0 byte: ln_binary) */
static void number (register struct file* f)
{
    unsigned n = 0;
    unsigned char part = 0;

    ln_h = 0;
    for (;;) {
        if (ENDED (f)) {
            if (!part) {
                break;
            }
            if (!bflag) {                               /* (A last line without its new line is another) */
                ln_h = ~ln_h;
            }
            part = 2;
        } else {
            ln_p = f->p;
            ln_n = f->left;
            part = !ln_num ();
            f->p = ln_p;
            f->left = ln_n;
            if (ln_binary) {
                return;
            }
        }
        if (part != 1) {
            if (n == BANKS * BANK_NUMS) {
                stop ("too big");
            }
            hy_bank (f->bank + (n >> 12));
            NUMS[n & (BANK_NUMS - 1)] = ln_h;
            ++n;
            ln_h = 0;
            if (part) {
                break;
            }
        }
    }
    f->lines = n;
}

static unsigned numof (register struct file* f, unsigned i)
{
    hy_bank (f->bank + (i >> 12));
    return NUMS[i & (BANK_NUMS - 1)];
}

#pragma static-locals (pop)

/* ---- The shortest way */

static void mark (unsigned char* bits, unsigned from, unsigned to)
{
    for (; from < to; ++from) {
        bits[from >> 3] |= 1 << (from & 7);
    }
}

static unsigned midx, midy;

#pragma static-locals (push, on)                        /* (None of these calls itself: their locals are quicker so) */

/* A place the shortest way from (x0, y0) to (x1, y1) goes through, about its middle: midx, midy.  (There's a line on
** each side, and the first two and the last two differ)
**   A diagonal d is x - y.  With c changes, from the start the diagonals fmin to fmax can be reached (each second one), and
** fwd[d] is how far along d; from the end the same, bmin to bmax and bwd.  Where the two meet is the middle */
static void middle (int x0, int x1, int y0, int y1)
{
    int dmin = x0 - y1, dmax = x1 - y0;
    int fmid = x0 - y0, bmid = x1 - y1;
    int fmin = fmid, fmax = fmid, bmin = bmid, bmax = bmid;
    unsigned char odd = (fmid - bmid) & 1;
    int d, x, y, lo, hi, best;
    register unsigned* p;
    register unsigned* q;
    unsigned* end;
    int* fwd;                                           /* How far each diagonal's got, from the start ... */
    int* bwd;                                           /*   and from the end */
    static int fwds[2 * COST_MAX + 5], bwds[2 * COST_MAX + 5];
    unsigned c;

    fwd = fwds + COST_MAX + 2 - fmid;                   /* (It goes no more than COST_MAX from the first) */
    bwd = bwds + COST_MAX + 2 - bmid;
    fwd[fmid] = x0;
    bwd[bmid] = x1;
    for (c = 1; ; ++c) {
        if (fmin > dmin) {                              /* From the start, a change more */
            --fmin;
            fwd[fmin - 1] = -1;
        } else {
            ++fmin;
        }
        if (fmax < dmax) {
            ++fmax;
            fwd[fmax + 1] = -1;
        } else {
            --fmax;
        }
        for (d = fmax; d >= fmin; d -= 2) {
            lo = fwd[d - 1];
            hi = fwd[d + 1];
            x = lo >= hi ? lo + 1 : hi;
            y = y1 + d;                                 /* (As far as either goes on d) */
            if (y > x1) {
                y = x1;
            }
            if (x < y) {
                p = xs + x;
                q = ys + (x - d);
                end = xs + y;
                while (*p == *q) {
                    ++q;
                    if (++p == end) {
                        break;
                    }
                }
                x = p - xs;
            }
            fwd[d] = x;
            if (odd && d >= bmin && d <= bmax && bwd[d] <= x) {
                midx = x;
                midy = x - d;
                return;
            }
        }
        if (bmin > dmin) {                              /* From the end */
            --bmin;
            bwd[bmin - 1] = 0x7FFF;
        } else {
            ++bmin;
        }
        if (bmax < dmax) {
            ++bmax;
            bwd[bmax + 1] = 0x7FFF;
        } else {
            --bmax;
        }
        for (d = bmax; d >= bmin; d -= 2) {
            lo = bwd[d - 1];
            hi = bwd[d + 1];
            x = lo < hi ? lo : hi - 1;
            y = y0 + d;
            if (y < x0) {
                y = x0;
            }
            if (x > y) {
                p = xs + x - 1;
                q = ys + (x - d) - 1;
                end = xs + y - 1;
                while (*p == *q) {
                    --q;
                    if (--p == end) {
                        break;
                    }
                }
                x = p + 1 - xs;
            }
            bwd[d] = x;
            if (!odd && d >= fmin && d <= fmax && x <= fwd[d]) {
                midx = x;
                midy = x - d;
                return;
            }
        }
        if (c == COST_MAX) {                            /* Too long about it: the one that's got furthest */
            best = -1;
            for (d = fmax; d >= fmin; d -= 2) {
                x = fwd[d] < x1 ? fwd[d] : x1;
                y = x - d;
                if (y > y1) {
                    y = y1;
                    x = y + d;
                }
                if (x + y > best) {
                    best = x + y;
                    midx = x;
                    midy = y;
                }
            }
            return;
        }
    }
}

/* The halves still to be done */
static struct box {
    unsigned x0, x1, y0, y1;
} box[BOXES_MAX];
static unsigned char boxes;

static void later (unsigned x0, unsigned x1, unsigned y0, unsigned y1)
{
    register struct box* b = &box[boxes++];

    b->x0 = x0;
    b->x1 = x1;
    b->y0 = y0;
    b->y1 = y1;
}

/* The lines up to mid that aren't on it: marked changed */
static void shortest (void)
{
    register struct box* b;
    unsigned x0, x1, y0, y1;

    boxes = 0;
    later (0, one.mid, 0, two.mid);
    while (boxes) {
        b = &box[--boxes];
        x0 = b->x0;
        x1 = b->x1;
        y0 = b->y0;
        y1 = b->y1;
        while (x0 < x1 && y0 < y1 && xs[x0] == ys[y0]) {
            ++x0;
            ++y0;
        }
        while (x0 < x1 && y0 < y1 && xs[x1 - 1] == ys[y1 - 1]) {
            --x1;
            --y1;
        }
        if (x0 == x1 || y0 == y1 || boxes > BOXES_MAX - 2) {
            mark (one.changed, x0, x1);
            mark (two.changed, y0, y1);
            continue;
        }
        middle (x0, x1, y0, y1);
        if (midx - x0 + midy - y0 < x1 - midx + y1 - midy) {    /* (The smaller half first: so few wait at a time) */
            later (midx, x1, midy, y1);
            later (x0, midx, y0, midy);
        } else {
            later (x0, midx, y0, midy);
            later (midx, x1, midy, y1);
        }
    }
}

#pragma static-locals (pop)

/* ---- What's said */

static unsigned char ischanged (register struct file* f, unsigned i)
{
    return i < f->mid && (all || (f->changed[i >> 3] & (1 << (i & 7))));
}

/* n lines from the i'th (0 on) after the first that differs, as numbers: "5,6"; none: the one before */
static void range (unsigned i, unsigned n)
{
    i += before;
    printf (n > 1 ? "%u,%u" : "%u", n ? i + 1 : i, i + n);
}

/* n lines of f, as they are */
static void lines (register struct file* f, char mark, unsigned n)
{
    char* q;
    unsigned m;

    for (; n; --n) {
        putchar (mark);
        putchar (' ');
        for (;;) {
            if (ENDED (f)) {
                puts ("\n\\ No newline at end of file");
                break;
            }
            q = memchr (f->p, '\n', f->left);
            m = q ? q + 1 - f->p : f->left;
            fwrite (f->p, 1, m, stdout);
            f->p += m;
            f->left -= m;
            if (q) {
                break;
            }
        }
    }
}

/* One change: n1 of one's lines from the i'th, n2 of two's from the j'th */
static void change (unsigned i, unsigned n1, unsigned j, unsigned n2)
{
    range (i, n1);
    putchar (n1 == 0 ? 'a' : n2 == 0 ? 'd' : 'c');
    range (j, n2);
    putchar ('\n');
    lines (&one, '<', n1);
    if (n1 && n2) {
        puts ("---");
    }
    lines (&two, '>', n2);
}

static void changes (void)
{
    unsigned i = 0, j = 0, n1, n2;

    while ((i < one.lines || j < two.lines) && !ferror (stdout)) {
        for (n1 = 0; ischanged (&one, i + n1); ++n1) {
        }
        for (n2 = 0; ischanged (&two, j + n2); ++n2) {
        }
        if (n1 == 0 && n2 == 0) {                       /* The same?  (They have the same number) */
            start (&one);
            start (&two);
            n1 = n2 = 1;
            if (!sameline ()) {                         /* (No: changed, then) */
                again (&one);
                again (&two);
                change (i, 1, j, 1);
            }
        } else {
            change (i, n1, j, n2);
        }
        i += n1;
        j += n2;
    }
}

/* ---- Two files */

/* f at the start of the file name.  OUT: 0: it can't be read (said) */
static unsigned char begin (register struct file* f, const char* name)
{
    f->name = name;
    f->at = 0;
    f->got = f->left = 0;
    f->p = f->buf;
    if ((f->fd = open (name, O_RDONLY)) < 0) {
        cant (name);
        return 0;
    }
    return 1;
}

/* f's numbers up to mid, from its banks to p in midbank */
static void gather (register struct file* f, unsigned* p)
{
    unsigned i, h;

    for (i = 0; i < f->mid; ++i) {
        h = numof (f, i);
        hy_bank (midbank);
        p[i] = h;
    }
    memset (f->changed, 0, sizeof f->changed);
}

/* What differs in the two, from the lines they're both at the start of (headed: "diff a b" before it) */
static void compare (unsigned char headed)
{
    unsigned i, n;

    differ = 1;
    ln_binary = 0;
    if (!qflag) {
        number (&one);
        if (!ln_binary) {
            number (&two);
        }
    }
    if (failed) {
        return;
    }
    if (qflag || ln_binary) {
        printf ("%s %s differ\n", one.name, two.name);
        return;
    }
    i = one.lines;
    n = two.lines;
    while (i && n && numof (&one, i - 1) == numof (&two, n - 1)) {
        --i;
        --n;
    }
    one.mid = i;
    two.mid = n;
    all = i + n > BANK_NUMS;                            /* (Too many to look into: one change, all of them) */
    if (!all) {
        xs = NUMS;
        ys = xs + i;
        gather (&one, xs);
        gather (&two, ys);
        hy_bank (midbank);
        shortest ();
    }
    if (headed) {
        printf ("diff %s %s\n", one.name, two.name);
    }
    again (&one);
    again (&two);
    changes ();
}

/* The two files compared */
static void files (const char* a, const char* b, unsigned char headed)
{
    unsigned char ended;

    if (!begin (&one, a)) {
        return;
    }
    if (!begin (&two, b)) {
        close (one.fd);
        return;
    }
    before = 0;
    for (;;) {                                          /* As far as they're the same */
        ended = ENDED (&one);
        if (ENDED (&two) && ended) {
            break;
        }
        start (&one);
        start (&two);
        if (!sameline ()) {
            again (&one);
            again (&two);
            compare (headed);
            break;
        }
        ++before;
    }
    close (one.fd);
    close (two.fd);
}

/* ---- Directories */

static unsigned char isdir (const char* name)
{
    struct stat st;

    if (stat (name, &st) != 0) {
        return 0;
    }
    return S_ISDIR (st.st_mode) != 0;
}

/* /name added to path (its length given).  OUT: 0: too long */
static unsigned char join (char* path, unsigned char len, const char* name)
{
    if (len + strlen (name) + 1 > HY_PATH_MAX) {
        errno = 0;
        say (name, "name too long");
        failed = 1;
        return 0;
    }
    if (len && path[len - 1] != '/') {
        path[len++] = '/';
    }
    strcpy (path + len, name);
    return 1;
}

/* What's in directory a (path1) and in b (path2) */
static void trees (unsigned char depth)
{
    unsigned char len1 = strlen (path1), len2 = strlen (path2), pass, was;
    DIR* dir;
    struct dirent* e;
    struct stat st;

    if (depth == DEPTH_MAX) {
        say (path1, "too deep");
        failed = 1;
        return;
    }
    for (pass = 0; pass < 2; ++pass) {                  /* a's, against b's; then b's that a hasn't */
        if ((dir = opendir (pass ? path2 : path1)) == 0) {
            cant (pass ? path2 : path1);
            continue;
        }
        while ((e = readdir (dir)) != 0) {
            if (join (path1, len1, e->d_name) && join (path2, len2, e->d_name)) {
                if (stat (pass ? path1 : path2, &st) != 0) {
                    differ = 1;
                    path1[len1] = path2[len2] = 0;
                    printf ("Only in %s: %s\n", pass ? path2 : path1, e->d_name);
                } else if (pass == 0) {
                    was = S_ISDIR (st.st_mode) != 0;
                    if (was != isdir (path1)) {
                        differ = 1;
                        printf ("%s %s differ\n", path1, path2);
                    } else if (was) {
                        trees (depth + 1);
                    } else {
                        files (path1, path2, 1);
                    }
                }
            }
            path1[len1] = path2[len2] = 0;
        }
        closedir (dir);
    }
}

/* The last part of a name */
static const char* base (const char* name)
{
    const char* p = strrchr (name, '/');

    return p ? p + 1 : name;
}

int main (int argc, char* argv[])
{
    const char* p;
    int i;
    unsigned char d1, d2;

    for (i = 1; i < argc && argv[i][0] == '-' && argv[i][1]; ++i) {
        if (strcmp (argv[i], "--") == 0) {
            ++i;
            break;
        }
        for (p = argv[i] + 1; *p; ++p) {
            switch (*p) {
            case 'b':   bflag = 1;  break;
            case 'q':   qflag = 1;  break;
            case 'r':   rflag = 1;  break;
            default:
                usage ();
            }
        }
    }
    if (argc - i != 2 || strlen (argv[i]) > HY_PATH_MAX || strlen (argv[i + 1]) > HY_PATH_MAX) {
        usage ();
    }
    strcpy (path1, argv[i]);
    strcpy (path2, argv[i + 1]);
    if ((one.bank = hy_banks_alloc (2 * BANKS + 1)) < 0) {
        stop ("out of memory");
    }
    two.bank = one.bank + BANKS;
    midbank = two.bank + BANKS;
    ln_table ();
    ln_b = bflag ? 0x80 : 0;
    d1 = isdir (path1);
    d2 = isdir (path2);
    if (d1 && d2) {
        if (!rflag) {
            say (path1, "is a directory");
            return 1;
        }
        trees (0);
    } else {
        if (d1) {
            join (path1, strlen (path1), base (path2));
        } else if (d2) {
            join (path2, strlen (path2), base (path1));
        }
        files (path1, path2, 0);
    }
    if (fflush (stdout) || ferror (stdout)) {
        if (_oserror != HY_E_PIPE) {        /* (A pipe whose reader has gone, as head does: not said) */
            cant ("write error");
        }
        hy_exits ("write error");
    }
    if (failed) {
        return 1;
    }
    if (differ) {
        hy_exits ("differ");
    }
    return 0;
}
