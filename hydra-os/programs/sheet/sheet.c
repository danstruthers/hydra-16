/*
** sheet.c - sheet [file], sheet -p file [cell=text ...]: a small spreadsheet: a grid of cells, 52 columns (A to AZ) by 999
** rows, each with text, a number or a formula (=sum(B2:B9)*2), whose numbers are the Hydra's, exact (screen.c).
**   -p: what the cells come to, a row a line, a tab between two cells; after each change that's asked for (sheet -p
** budget.sht B2=0.30 B9==sum(B2:B8)), a cell and what's to be in it (nothing: it's emptied).  The file isn't changed.
**   A file is text, a line a cell: its name, a space, and what's in it as typed.  "width A 14" and "format B 2" are a
** column's (its characters; its decimals); a line that starts with # is passed over.
**   Its status: none; "usage"; or what's wrong with the file.
*/

#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include "sheet.h"

#pragma static-locals (on)

#define LINE        (TEXT_MAX + 12)

unsigned char widths[COLS];
static char line[LINE + 1];
static unsigned char buf[256];          /* A file's, as it's read, and what's written */
static unsigned char on;                /* What's in it to be written */
int ofd = 1;
unsigned char owrong;

/* ---- Writing */

void flush (void)
{
    if (on) {
        if (write (ofd, buf, on) != on) {
            owrong = 1;
        }
        on = 0;
    }
}

void __fastcall__ o_ch (char c)
{
    buf[on] = c;
    if (++on == 255) {
        flush ();
    }
}

void __fastcall__ o_str (register const char* s)
{
    while (*s) {
        o_ch (*s++);
    }
}

char* __fastcall__ letters (char* b, unsigned char c)
{
    char* p = b;

    if (c >= 26) {
        *p++ = 'A' - 1 + c / 26;
        c %= 26;
    }
    *p = 'A' + c;
    p[1] = 0;
    return b;
}

/* ---- Reading */

static char say[100];                   /* What's wrong */
static unsigned char absent;            /* <> 0: there's no such file */

/* It ends, saying why: a status of its own, or what comes after "sheet: " */
static void fail (const char* what)
{
    write (2, what, strlen (what));
    write (2, "\n", 1);
    hy_exits (*what == 'u' ? "usage" : what + 7);
}

/* A column's setting at s, " A 14": lcol, and its number (0xFF: there isn't one) */
static unsigned char __fastcall__ setting (const char* s)
{
    char name[4];
    unsigned char k, n;

    while (*s == ' ') {
        ++s;
    }
    for (k = 0; k < 2 && s[k] && s[k] != ' '; ++k) {
        name[k] = s[k];
    }
    name[k] = '1';                                          /* (Read as its first cell) */
    name[k + 1] = 0;
    if (s[k] != ' ' || cellname (name) == 0) {
        return 0xFF;
    }
    s += k + 1;
    n = atoi (s);
    return *s >= '0' && *s <= '9' ? n : 0xFF;
}

/* say = "sheet: ", then what and more of them */
const char* __fastcall__ saying (const char* a, const char* b, const char* c)
{
    strcpy (say, "sheet: ");
    strncat (say, a, 40);
    strcat (say, b);
    strncat (say, c, 40);
    return say;
}

/* The line in line put in the sheet: 0; 1: it isn't a cell; 2: there's no room */
static unsigned char take (void)
{
    register const char* s;
    unsigned char w;

    if (line[0] == 0 || line[0] == '#') {
        return 0;
    }
    if ((s = cellname (line)) != 0) {
        if (*s != ' ') {
            return *s != 0;
        }
        ++s;
        return strlen (s) > TEXT_MAX ? 1 : put (lrow, s) < 0 ? 2 : 0;
    }
    if (strncmp (line, "width ", 6) == 0 && (w = setting (line + 6)) > 2 && w < 100) {
        widths[lcol] = w;
        return 0;
    }
    if (strncmp (line, "format ", 7) == 0 && (w = setting (line + 7)) < 10) {
        decimals[lcol] = w;
        return 0;
    }
    return 1;
}

/* The file read: 0; or what's wrong with it */
static const char* __fastcall__ load (const char* path)
{
    int fd, n;
    unsigned at, k;
    unsigned char len, bad;
    char c;

    if ((fd = open (path, O_RDONLY)) < 0) {
        absent = _oserror == HY_E_NOENT;
        return saying (path, ": ", _stroserror (_oserror));
    }
    at = 1;
    len = bad = 0;
    while (bad == 0 && (n = read (fd, buf, sizeof buf)) > 0) {
        for (k = 0; k < n; ++k) {
            c = buf[k];
            if (c == '\n') {
                line[len] = 0;
                if ((bad = take ()) != 0) {
                    break;
                }
                len = 0;
                ++at;
            } else if (c != '\r') {
                if (len == LINE) {
                    bad = 1;
                    break;
                }
                line[len++] = c;
            }
        }
    }
    close (fd);
    if (n < 0) {
        return saying (path, ": ", _stroserror (_oserror));
    }
    if (bad == 0 && len) {
        line[len] = 0;
        bad = take ();
    }
    if (bad) {
        utoa (at, line, 10);
        saying (path, ": line ", line);
        strcat (say, bad == 1 ? ": not a cell" : ": no room for any more");
        return say;
    }
    return 0;
}

/* What the cells come to */
static void print (void)
{
    unsigned r;
    unsigned char c, n;
    char* s;

    for (r = 0; r < nrows; ++r) {
        n = 0;
        for (c = 0; c < ncols; ++c) {
            lcol = c;
            s = show (r, 0);
            if (*s) {
                for (; n; --n) {
                    o_ch ('\t');
                }
                o_str (s);
            }
            ++n;
        }
        o_ch ('\n');
    }
    flush ();
}

int main (int argc, char* argv[])
{
    const char* wrong;
    const char* name;
    int k;
    unsigned char p;

    p = argc > 1 && strcmp (argv[1], "-p") == 0;
    name = argc > 1 + p ? argv[1 + p] : "";
    if (p ? argc < 3 : argc > 2 || *name == '-' || strlen (name) > HY_PATH_MAX) {
        fail ("usage: sheet [file]\n       sheet -p file [cell=text ...]");
    }
    if (num_init () < 0) {
        fail ("sheet: no number libraries");
    }
    if (cells_init () < 0) {
        fail ("sheet: no RAM banks free");
    }
    memset (widths, WIDTH, sizeof widths);
    memset (decimals, FREE, sizeof decimals);
    if (!p && *name) {
        o_str ("Opening ");
        o_str (name);
        o_str (" ...\n");
        flush ();
    }
    gen = 1;
    if (*name && (wrong = load (name)) != 0 && (p || !absent)) {           /* (A new one) */
        fail (wrong);
    }
    work ();
    if (!p) {
        screen (name);
        return 0;
    }
    for (k = 3; k < argc; ++k) {
        if ((wrong = cellname (argv[k])) == 0 || *wrong != '=' || strlen (++wrong) > TEXT_MAX) {
            fail (saying (argv[k], ": not a cell and its text", ""));
        }
        ++gen;
        if (put (lrow, wrong) < 0) {
            fail ("sheet: no room for any more");
        }
        work ();
    }
    print ();
    return 0;
}
