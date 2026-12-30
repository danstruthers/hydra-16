/*
** cal.c - cal [-m] [month] [year]: a month's calendar, or a whole year's (a year alone); none: this month's, with today
** marked at a console.  A number from 1 to 12 alone is a month of this year.  -m: weeks start on Monday, not Sunday.  The
** years are the Gregorian calendar's, 1583 to 9999.
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <hydra.h>

#define WIDTH       20          /* A month's: seven days of two, and the spaces between */
#define ROWS        8           /* Its name, the days' names, six weeks */
#define GAP         2           /* Between months */

static const char* const names[] = { "January", "February", "March", "April", "May", "June", "July", "August", "September",
    "October", "November", "December" };
static const unsigned char days[] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };

static unsigned char monday;
static unsigned thisyear;
static unsigned char thismonth, today;

static void usage (void)
{
    fputs ("usage: cal [-m] [month] [year]\n", stderr);
    hy_exits ("usage");
}

static unsigned char leap (unsigned y)
{
    return y % 4 == 0 && (y % 100 != 0 || y % 400 == 0);
}

static unsigned char length (unsigned y, unsigned char m)
{
    return m == 1 && leap (y) ? 29 : days[m];
}

/* The day of the week month m (0-11) of year y starts on: 0, the week's first */
static unsigned char first (unsigned y, unsigned char m)
{
    unsigned p = y - 1;
    unsigned long n = 365UL * p + p / 4 - p / 100 + p / 400 + 1;    /* (1 January of year 1: a Monday) */
    unsigned char i;

    for (i = 0; i < m; ++i) {
        n += length (y, i);
    }
    return (n + 7 - monday) % 7;
}

/* Today, from the clock */
static void now (void)
{
    unsigned n = hy_time () / 86400UL;
    unsigned k;

    for (thisyear = 2000; n >= (k = leap (thisyear) ? 366 : 365); ++thisyear) {
        n -= k;
    }
    for (thismonth = 0; n >= (k = length (thisyear, thismonth)); ++thismonth) {
        n -= k;
    }
    today = n + 1;
}

/* Row r of a month: WIDTH characters at to.  withyear: its year after its name */
static void row (unsigned y, unsigned char m, unsigned char r, char* to, unsigned char withyear)
{
    static char name[16];
    unsigned char i, n;
    int d;

    memset (to, ' ', WIDTH);
    if (r == 0) {
        strcpy (name, names[m]);
        if (withyear) {
            sprintf (name + strlen (name), " %u", y);
        }
        n = strlen (name);
        memcpy (to + (WIDTH - n) / 2, name, n);
    } else if (r == 1) {
        memcpy (to, monday ? "Mo Tu We Th Fr Sa Su" : "Su Mo Tu We Th Fr Sa", WIDTH);
    } else {
        d = 7 * (r - 2) + 1 - first (y, m);
        n = length (y, m);
        for (i = 0; i < 7; ++i, ++d, to += 3) {
            if (d > 0 && d <= n) {
                if (d > 9) {
                    to[0] = '0' + d / 10;
                }
                to[1] = '0' + d % 10;
            }
        }
    }
}

/* n characters at s, less the spaces at their end, a line */
static void put (char* s, unsigned char n)
{
    while (n && s[n - 1] == ' ') {
        --n;
    }
    s[n] = 0;
    puts (s);
}

static void month (unsigned y, unsigned char m)
{
    static char line[WIDTH + 1];
    char* p;
    unsigned char r;
    unsigned char mark = first (y, m) + today - 1;      /* (Today's place in the weeks) */
    unsigned char marked = y == thisyear && m == thismonth && isatty (1);

    for (r = 0; r < ROWS; ++r) {
        row (y, m, r, line, 1);
        if (r == ROWS - 1 && strspn (line, " ") == WIDTH) {
            break;                                      /* (No sixth week) */
        }
        line[WIDTH] = 0;
        if (marked && r == 2 + mark / 7) {              /* (Today: in reverse) */
            p = line + 3 * (mark % 7);
            fwrite (line, 1, p - line, stdout);
            printf ("\033[7m%.2s\033[27m", p);
            put (p + 2, line + WIDTH - (p + 2));
        } else {
            put (line, WIDTH);
        }
    }
}

static void year (unsigned y)
{
    static char line[3 * WIDTH + 2 * GAP + 1];
    unsigned char m, r, i;

    printf ("%*s%u\n", (3 * WIDTH + 2 * GAP - 4) / 2, "", y);
    for (m = 0; m < 12; m += 3) {
        putchar ('\n');
        for (r = 0; r < ROWS; ++r) {
            memset (line, ' ', sizeof line - 1);
            for (i = 0; i < 3; ++i) {
                row (y, m + i, r, line + i * (WIDTH + GAP), 0);
            }
            if (r < ROWS - 1 || strspn (line, " ") < sizeof line - 1) {
                put (line, sizeof line - 1);
            }
        }
    }
}

static unsigned number (const char* s)
{
    char* e;
    unsigned long n = strtoul (s, &e, 10);

    if (*e || e == s || *s == '-' || n > 9999) {
        usage ();
    }
    return n;
}

int main (int argc, char* argv[])
{
    unsigned m, y;

    if (argc > 1 && strcmp (argv[1], "-m") == 0) {
        monday = 1;
        ++argv;
        --argc;
    }
    now ();
    m = thismonth + 1;
    y = thisyear;
    if (argc > 3) {
        usage ();
    }
    if (argc > 1) {
        m = number (argv[1]);
        if (argc == 3) {
            y = number (argv[2]);
        } else if (m > 12) {
            y = m;
            m = 0;
        } else if (m == 0) {
            usage ();
        }
    }
    if (y < 1583 || m > 12 || (m == 0 && argc == 3)) {
        usage ();
    }
    if (m) {
        month (y, m - 1);
    } else {
        year (y);
    }
    return 0;
}
