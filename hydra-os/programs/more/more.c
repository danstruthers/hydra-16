/*
** more.c - more [file ...]: the files (none: fd 0) a screen at a time, whatever the window's size, with "--more--" on
** its last line and a key waited for: space, Enter or Page Down for the next screen, b or Page Up for the one before, j
** and k (or down and up) a line on and back, g and G (or Home and End) the start and the end, /word for the next line it's
** in (a regular expression, as grep's; large and small letters the same) and n for the one after, h for the keys, q to
** stop.  It ends at the text's end; come to by G, or a word found there, it waits ("--end--"), so there's a way back.
** Its output not a console: all of it, as cat's.
**   The text is read as it's shown (a pipe's writer waits for it) and kept in the task's RAM banks, for the way back: a
** text longer than those loses its start, a bank at a time.  A place in it is a number of bytes from its start.  The rows
** are the terminal's: a line longer than one goes on in the next.  An escape sequence has no width, and a CR, or any
** other control but a tab, isn't shown.
*/

#include <conio.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <hydra.h>
#include "../../lib/regexp/regexp.h"

#define BANK        ((unsigned char*) HY_BANK_WINDOW)
#define BLOCK       8192U       /* A bank */
#define BLOCKS_MAX  128         /* Of them, at most */
#define CHUNK       512         /* Read at a time */
#define WORD_MAX    60          /* What's looked for */
#define LINE_MAX    250         /* A line's piece, looked in */
#define BACK_MAX    2000        /* As far back as a line's start is looked for */
#define NOWHERE     0xFFFFFFFFUL

#define BLOCK_OF(p) ((unsigned) ((p) >> 8) >> 5)
#define PLACE_OF(p) ((unsigned) (p) & (BLOCK - 1))

static unsigned char slots[BLOCKS_MAX];                 /* The banks: block b's is slots[b % nslots] ... */
static unsigned char nslots, full;                      /*   once there are no more (full) */
static unsigned long low, end;                          /* The text kept: from low to end */
static unsigned char eof;                               /* That's all there is */

static char** names;                                    /* The files still to read */
static int fd = -1;
static unsigned char code, tty;

static unsigned char width, page;                       /* The rows' width; a screen's, less the last */
static unsigned long bottom;                            /* The row after the last shown */

static struct regexp expr;
static unsigned char sought;                            /* expr is one */
static unsigned long found;                             /* The line it was found in */

static void say (const char* name)
{
    fflush (stdout);
    fprintf (stderr, "more: %s: %s\n", name, _oserror ? _stroserror (_oserror) : strerror (errno));
    code = 1;
}

/* ---- The text */

/* The next file open.  OUT: 0: there are no more */
static unsigned char next (void)
{
    while (*names) {
        if ((fd = open (*names, O_RDONLY)) >= 0) {
            return 1;
        }
        say (*names++);
    }
    return 0;
}

/* Block b's bank selected.  (A variable of its own: hydrabase.h says why) */
static void choose (unsigned b)
{
    unsigned char k = slots[full ? b % nslots : b];

    hy_bank (k);
}

static unsigned char byte (unsigned long place)
{
    choose (BLOCK_OF (place));
    return BANK[PLACE_OF (place)];
}

/* Some more of the text read.  OUT: 0: there's none (eof) */
static unsigned char fill (void)
{
    int n;
    unsigned b, at;

    if (eof) {
        return 0;
    }
    b = BLOCK_OF (end);
    at = PLACE_OF (end);
    if (at == 0) {                                      /* A new block: a bank for it, or the first one's */
        if (!full) {
            if (b == BLOCKS_MAX || (n = hy_banks_alloc (1)) < 0) {
                if (b < 2) {
                    fputs ("more: no memory\n", stderr);
                    exit (1);
                }
                full = 1;
            } else {
                slots[nslots++] = n;
            }
        }
        if (full) {
            low = (unsigned long) (b - nslots + 1) << 13;
            for (at = BACK_MAX; --at && byte (low++) != '\n'; ) {      /* (From a line's start) */
            }
            at = 0;
        }
    }
    for (;;) {
        choose (b);
        n = read (fd, BANK + at, BLOCK - at < CHUNK ? BLOCK - at : CHUNK);
        if (n > 0) {
            end += n;
            return 1;
        }
        if (n < 0) {
            say (*names ? *names : "read error");
        }
        if (*names) {                                   /* (Its end: the next file) */
            close (fd);
            ++names;
        }
        if (!next ()) {
            eof = 1;
            return 0;
        }
    }
}

#pragma static-locals (push, on)

static unsigned long pos;                               /* The next byte's place ... */
static unsigned char* p;                                /*   where it is ... */
static unsigned left;                                   /*   and how many there are from it on, in its block */

static void from (unsigned long place)
{
    pos = place;
    left = 0;
}

/* The next byte's there (the text read on as far as it, its bank selected): not at the end */
static unsigned char there (void)
{
    unsigned at;

    while (pos >= end) {
        if (!fill ()) {
            return 0;
        }
    }
    at = PLACE_OF (pos);
    p = BANK + at;
    left = BLOCK - at;
    if (end - pos < left) {
        left = end - pos;
    }
    choose (BLOCK_OF (pos));
    return 1;
}

#define NEXT()      (++p, ++pos, --left)

/* The row at pos: pos on to the next one; shown, if show is */
static void row (unsigned char show)
{
    unsigned char col = 0, c, esc = 0, n;

    while (left || there ()) {
        c = *p;
        if (esc) {                                      /* A sequence: as it is, to its last byte */
            if (c < ' ') {
                esc = 0;
                continue;
            }
            if (show) {
                putchar (c);
            }
            esc = esc == 1 ? (c == '[' ? 2 : 0) : c < '@' ? 2 : 0;
        } else if (c == '\n') {
            NEXT ();
            break;
        } else if (c == 27) {
            if (show) {
                putchar (c);
            }
            esc = 1;
        } else if (c == '\t') {
            if (col == width) {
                break;
            }
            n = 8 - (col & 7);
            if (n > width - col) {
                n = width - col;
            }
            col += n;
            if (show) {
                do {
                    putchar (' ');
                } while (--n);
            }
        } else if (c >= ' ' && c != 127) {
            if (col == width) {
                break;
            }
            ++col;
            if (show) {
                putchar (c);
            }
        }
        NEXT ();
    }
    if (show) {
        putchar ('\n');
        left = 0;                                       /* (The output's buffer may be written: its bank chosen again) */
    }
}

/* The start of the line that the byte before place is in */
static unsigned long start (unsigned long place)
{
    unsigned n = BACK_MAX;

    if (place > low) {
        --place;                                        /* (That byte: its own new line, or in it) */
    }
    while (place > low && --n && byte (place - 1) != '\n') {
        --place;
    }
    return place;
}

/* The row n rows before the one at place, or the first there is */
static unsigned long back (unsigned long place, unsigned char n)
{
    static unsigned long rows[256];                     /* (A line's rows: the last 256 of them) */
    unsigned char k, m;
    unsigned long first;

    while (n && place > low) {
        first = start (place);
        k = m = 0;
        for (from (first); pos < place; ) {
            rows[k++] = pos;
            if (m != 255) {
                ++m;
            }
            row (0);
        }
        if (m >= n) {
            return rows[(unsigned char) (k - n)];
        }
        n -= m;
        place = first;
    }
    return place;
}

/* The next line from place on that expr is in, or NOWHERE */
static unsigned long find (unsigned long place)
{
    static char line[LINE_MAX];
    unsigned char n, c;

    from (place);
    while (left || there ()) {
        place = pos;
        n = 0;
        c = 0;
        while (n < LINE_MAX && (left || there ())) {
            c = *p;
            NEXT ();
            if (c == '\n') {
                break;
            }
            line[n++] = c;
        }
        if (re_test (&expr, line, n)) {
            return place;
        }
    }
    return NOWHERE;
}

#pragma static-locals (pop)

/* ---- The screen */

static void size (void)
{
    unsigned char h;

    screensize (&width, &h);
    if (width < 10) {
        width = 80;
    }
    page = h < 3 ? 23 : h - 1;
}

/* n rows on from bottom.  OUT: 0: there were no more */
static unsigned char on (unsigned char n)
{
    from (bottom);
    while (n && (left || there ())) {
        row (1);
        --n;
    }
    bottom = pos;
    return left || there ();
}

/* The screen cleared, and the one that starts at place shown */
static void show (unsigned long place)
{
    fputs ("\033[H\033[2J", stdout);
    bottom = place;
    on (page);
}

static void wipe (void)
{
    fputs ("\r\033[K", stdout);
}

/* Something on the last line, and a key */
static unsigned char ask (const char* s)
{
    unsigned char c;

    fputs (s, stdout);
    fflush (stdout);
    c = cgetc ();
    wipe ();
    return c;
}

/* What to look for, typed.  OUT: 0: nothing, or not an expression */
static unsigned char word (void)
{
    static char s[WORD_MAX + 1];
    unsigned char n = 0, c;
    const char* why;

    putchar ('/');
    for (;;) {
        fflush (stdout);
        c = cgetc ();
        if (c == '\n') {
            break;
        }
        if (c == CH_ESC || ((c == 8 || c == 127) && n == 0)) {
            wipe ();
            return 0;
        }
        if (c == 8 || c == 127) {
            --n;
            fputs ("\b \b", stdout);
        } else if (c >= ' ' && c < 127 && n < WORD_MAX) {
            s[n++] = c;
            putchar (c);
        }
    }
    wipe ();
    s[n] = 0;
    if (n == 0) {                                       /* (None: the last one again) */
        return sought;
    }
    if (sought) {
        free (expr.states);
        free (expr.sets);
    }
    expr.sets = 0;
    sought = 0;
    if ((why = re_comp (&expr, s, 1, 0)) != 0) {
        fputs (why, stdout);
        fputs (": ", stdout);
        return 0;
    }
    sought = 1;
    found = NOWHERE;
    return 1;
}

int main (int argc, char* argv[])
{
    unsigned char c, more, jumped = 0;
    unsigned long place, top;

    if (argc > 1 && argv[1][0] == '-' && argv[1][1]) {
        if (strcmp (argv[1], "--")) {
            fputs ("usage: more [file ...]\n", stderr);
            hy_exits ("usage");
        }
        ++argv;
        --argc;
    }
    names = argv + 1;
    if (argc < 2) {
        fd = 0;
    } else if (!next ()) {
        return code;
    }
    tty = isatty (1);
    if (tty) {
        size ();
    }
    if (!tty) {
        static char b[CHUNK];
        int n;

        do {
            while ((n = read (fd, b, CHUNK)) > 0) {
                if (fwrite (b, 1, n, stdout) != n) {
                    hy_exits ("write error");
                }
            }
            if (*names) {
                close (fd);
                ++names;
            }
        } while (next ());
        return code;
    }

    more = on (page);
    while (more || jumped) {
        c = ask (more ? "--more--" : "--end--");
        switch (c) {
        case 'q':
        case 'Q':
            return code;
        case ' ':
        case 'f':
        case '\n':
        case CH_PAGE_DOWN:
            if (!more) {
                return code;
            }
            jumped = 0;
            more = on (page);
            break;
        case 'j':
        case CH_CURS_DOWN:
            if (more) {
                more = on (1);
                jumped = 1;
            }
            break;
        case 'b':
        case CH_PAGE_UP:
        case 'k':
        case CH_CURS_UP:
        case 'g':
        case CH_HOME:
        case CH_RESIZE:
            top = back (bottom, page);
            if (c == 'g' || c == CH_HOME) {
                top = low;
            } else if (c == CH_RESIZE) {
                size ();
            } else {
                top = back (top, c == 'b' || c == CH_PAGE_UP ? page : 1);
            }
            show (top);
            jumped = 1;
            more = there ();
            break;
        case 'G':
        case CH_END:
            while (fill ()) {
            }
            show (back (end, page));
            jumped = 1;
            more = 0;
            break;
        case '/':
            if (!word ()) {
                break;
            }
            /* Fall through */
        case 'n':
            if (!sought) {
                break;
            }
            if (found == NOWHERE || found < low) {      /* From the screen's first line; or the one after the last found */
                place = back (bottom, page);
            } else {
                from (found);
                do {
                    c = 0;
                    if (left || there ()) {
                        c = *p;
                        NEXT ();
                    } else {
                        break;
                    }
                } while (c != '\n');
                place = pos;
            }
            if ((place = find (place)) == NOWHERE) {
                fputs ("not found: ", stdout);
                break;
            }
            found = place;
            show (place);
            jumped = 1;
            more = there ();
            break;
        default:                                        /* (h, or one it hasn't) */
            fputs ("space: on  b: back  j k: a line  g G: start, end  /word n: find  q: stop ", stdout);
        }
    }
    return code;
}
