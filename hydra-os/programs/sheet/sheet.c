/*
** sheet.c - sheet [file], sheet -p file [cell=text ...]: a small spreadsheet: a grid of cells, 52 columns (A to AZ) by 999
** rows, each with text, a number or a formula (=sum(B2:B9)*2), whose numbers are the Hydra's, exact.
**   The screen, what changes the sheet there and what saves it are three bank programs, sheetscr, sheetops and sheetio
** (sheet.h), loaded as it starts from lib/sheet beside the bin that sheet's in, or from /lib/sheet.  sheet -p needs none.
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
#include <bankprog.h>
#include "sheet.h"

#pragma static-locals (on)

unsigned char widths[COLS];
static unsigned char buf[256];          /* A file's, as it's read, and what's written */
static unsigned char on;                /* What's in it to be written */
int ofd = 1;
unsigned char owrong;

/* What the bank programs share (sheet.h) */
#define LINE        (TEXT_MAX + 12)
static char line[LINE + 1];             /* A line of a file that's read */
char text[TEXT_MAX + 1];
char has[TEXT_MAX + 1];
char path[HY_PATH_MAX + 1];
char last1[10];
unsigned told;
const char* said;
unsigned char cc, lc, rc, bc1, bc2, goc, relaid;
unsigned cr, br1, br2, gor, amount, ver, saved, first, final;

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

void __fastcall__ o_num (unsigned n)
{
    char b[6];

    o_str (utoa (n, b, 10));
}

void __fastcall__ o_letters (unsigned char c)
{
    char b[3];

    o_str (letters (b, c));
}

void busy (void)
{
    static unsigned char often;

    if ((++often & 15) == 0 && told && (int) ((unsigned) hy_ticks () - told) > HY_TICK_HZ / 2) {
        told = 0;
        o_str (last1);
        o_str (" Working it out ...\033[K");
        flush ();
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
static unsigned char accept (void)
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
                if ((bad = accept ()) != 0) {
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
        bad = accept ();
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

/* ---- What the bank programs call, each by its b_ name (bank.s) */

void __fastcall__ typed (unsigned char c, unsigned r)
{
    register unsigned char* p;
    unsigned char n;
    ref f;

    n = 0;
    lcol = c;
    if ((f = look (r)) != 0) {
        p = at (f);
        n = p[7];
        memcpy (has, p + (p[0] == K_FORM ? FHEAD : HEAD), n);
    }
    has[n] = 0;
}

unsigned char __fastcall__ altered (unsigned r)
{
    unsigned char c;
    ref f;

    for (c = lc; c <= rc; ++c) {
        lcol = c;
        if ((f = look (r)) != 0 && ((struct cell*) at (f))->chg == gen) {
            return 1;
        }
    }
    return 0;
}

const char* __fastcall__ shown (unsigned r, unsigned char width)
{
    const char* s = show (r, width);

    return (unsigned) s < 0x8000 ? s : strcpy ((char*) tmp, s);     /* (A number's: in sbank) */
}

void __fastcall__ fetch (unsigned char* to, ref r, unsigned n)
{
    memcpy (to, at (r), n);
}

void __fastcall__ store (ref r, const unsigned char* from, unsigned n)
{
    memcpy (at (r), from, n);
}

/* ---- The bank programs.  The screen's is loaded before the file's read, and the others once it's drawn, so there's
** something to see sooner.  The sheet may take every bank that's left: theirs are held till then, so that none is given
** up for another, as they call each other (by act) */

static char names[4][HY_PATH_MAX + 20];                     /* Their files, and sheet's exports */
static struct bank_fn* scr;
static struct bank_fn* typing;
static struct bank_fn* ops;
static struct bank_fn* io;
static int held[3];                                         /* (The two's, and the loader's: then the spare one) */

unsigned char __fastcall__ act (unsigned char what)
{
    return bank_call (what >= A_SAVE ? io : ops, unsigned char __fastcall__ (*)(unsigned char), what);
}

/* They're loaded, from the folder in line, and its sheet.exp this sheet's (sheetscr's kin): 0: they aren't, and bad says
** what's wrong */
static const char* bad;

static unsigned char loaded (void)
{
    static const char* const files[] = { "sheet.exp", "sheetscr.bp", "sheetops.bp", "sheetio.bp" };
    unsigned char k;

    for (k = 0; k < 4; ++k) {
        strcat (strcpy (names[k], line), files[k]);
    }
    bank_setup (names[0], 0, 0);
    if ((scr = bank_fn (names[1], "kin")) != 0 && bank_call (scr, unsigned (*)(void)) != KIN) {
        bad = "sheet: lib/sheet is another sheet's";
        return 0;
    }
    if (bad == 0) {
        bad = "sheet: its lib/sheet isn't there";
    }
    return scr != 0 && (scr = bank_fn (names[1], "screen")) != 0 && (typing = bank_fn (names[1], "typing")) != 0;
}

static void unloaded (void)
{
    fail (bank_err == BE_BANK ? "sheet: no RAM banks free" : bad);
}

/* The screen's: in lib/sheet beside the bin sheet's in, or in /lib/sheet */
static void children (void)
{
    int fd, n;
    unsigned char k;
    char* p;

    n = 0;
    if ((fd = open ("/env/prog", O_RDONLY)) >= 0) {
        n = read (fd, line, HY_PATH_MAX);
        close (fd);
    }
    line[n > 0 ? n : 0] = 0;
    for (n = 0; n < 2 && (p = strrchr (line, '/')) != 0; ++n) {
        *p = 0;
    }
    strcat (line, "/lib/sheet/");
    if (!loaded ()) {
        strcpy (line, "/lib/sheet/");
        if (bank_err == BE_BANK || !loaded ()) {
            unloaded ();
        }
    }
    for (k = 0; k < 3; ++k) {
        if ((held[k] = hy_banks_alloc (1)) < 0) {
            bank_err = BE_BANK;
            unloaded ();
        }
    }
}

/* The others */
static void others (void)
{
    unsigned char k;

    for (k = 0; k < 3; ++k) {
        hy_banks_free (held[k], 1);
    }
    if ((ops = bank_fn (names[2], "change")) == 0 || (io = bank_fn (names[3], "files")) == 0) {
        o_str ("\033[?25h\033[2J\033[H");
        flush ();
        unloaded ();
    }
    keepspare ();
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
    if (!p) {
        if (*name) {
            o_str ("Opening ");
            o_str (name);
            o_str (" ...\n");
            flush ();
        }
        children ();
    }
    gen = 1;
    if (*name && (wrong = load (name)) != 0 && (p || !absent)) {           /* (A new one) */
        fail (wrong);
    }
    work ();
    if (!p) {
        bank_call (scr, void __fastcall__ (*)(const char*), name);
        others ();
        bank_call (typing, void (*)(void));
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
