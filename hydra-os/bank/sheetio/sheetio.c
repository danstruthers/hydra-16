/*
** sheetio.c - the sheet written to its file; a CSV file read and written; and the help's text.  A bank program of sheet's
** (../../programs/sheet/sheet.h: its memory, and the b_ functions).
**   A CSV file is a PC's spreadsheet's: a row a line, a comma (or a ; or a tab: its first line says which) between two cells,
** and quotes round one that has a comma, a quote (written twice) or a new line in it.  Its letters are UTF-8 (or Latin-1, as
** older ones are), and the sheet's are the console's.
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include "../../programs/sheet/sheet.h"

#pragma static-locals (on)

static unsigned char sep;               /* What's between two cells in the CSV file that was read */

/* ---- CSV, read */

/* Characters past Latin-1 that the console has (its euro is $A4), or that it has something like */
static const unsigned past[] = { 0x2010, 0x2011, 0x2013, 0x2014, 0x2018, 0x2019, 0x201C, 0x201D, 0x2022, 0x2026, 0x20AC,
    0x2212 };
static const char like[] = "----''\"\"*.\xA4-";

static unsigned char odd;               /* <> 0: it was one of those (so a \" isn't the file's) */

/* The next character, as the console has it (0: the end).  A CR is passed over, and a PC's mark for UTF-8 */
static unsigned char letter (void)
{
    static unsigned char c, d, n;
    static unsigned u;

    odd = 0;
    for (;;) {
        c = byte ();
        if (ended) {
            return 0;
        }
        if (c == '\r' || c == 0) {
            continue;
        }
        if (c < 0xC2 || c > 0xF4) {
            return c;
        }
        d = byte ();
        if (!ended) {
            --bufat;                                          /* (Only looked at) */
        }
        if (ended || (d & 0xC0) != 0x80) {                  /* (Latin-1, then) */
            ended = 0;
            return c;
        }
        n = c < 0xE0 ? 1 : c < 0xF0 ? 2 : 3;
        u = n == 1 ? c & 0x1F : n == 2 ? c & 0x0F : 0;
        d = n;
        do {
            u = u << 6 | (byte () & 0x3F);
        } while (--d);
        if (n == 1 && u < 0x100) {
            return u == 0xA0 ? ' ' : u;
        }
        if (u == 0xFEFF) {
            continue;
        }
        if (n < 3) {
            for (d = 0; d < sizeof past / sizeof past[0]; ++d) {
                if (past[d] == u) {
                    odd = 1;
                    return like[d];
                }
            }
        }
        return '?';
    }
}

static unsigned char over;              /* <> 0: the cell's text is too long */

/* The next cell's text in text, and what comes after it: sep, a new line, or 0 (the end) */
static unsigned char cell (void)
{
    static unsigned char c, q, n;

    n = over = 0;
    text[0] = 0;
    q = 0;                                                  /* (1: in quotes; 2: after a quote there) */
    for (;;) {
        c = letter ();
        if (c == '\n') {
            ++amount;
        }
        if (ended) {
            break;
        }
        if (q == 1) {
            if (c == '"' && !odd) {
                q = 2;
                continue;
            }
            if (c == '\n') {
                c = ' ';
            }
        } else if (c == '"' && !odd && q == 2) {
            q = 1;
        } else if (c == sep || c == '\n') {
            break;
        } else if (c == '"' && !odd && strspn (text, " ") == n) {
            n = 0;
            q = 1;
            continue;
        } else if (c == ' ' && q == 2) {
            continue;
        }
        if (n == TEXT_MAX) {
            over = 1;
        } else {
            text[n++] = c;
        }
        text[n] = 0;
    }
    text[n] = 0;
    return c;
}

/* text as it's typed in a cell.  A PC's number ($1,234.56, (5.00), 12%, 1.5E+03) is made a plain one; and a ' put before
** what isn't meant as a number, 007 or 3/4, or that starts with one */
static void clean (void)
{
    static unsigned char n, run, neg, commas, made;
    static int point, e;
    static char* end;
    static const char* p;
    register char* s = text;

    while (*s == ' ') {
        ++s;
    }
    end = s + strlen (s);
    while (end != s && end[-1] == ' ') {
        --end;
    }
    made = s != text;                                       /* (<> 0: sheet wouldn't read it as it is) */
    n = run = neg = commas = 0;
    point = -1;
    e = 0;
    if (*s == '(' && end[-1] == ')') {
        made = neg = 1;
        ++s;
        --end;
    }
    if (*s == '-' || *s == '+') {
        neg ^= *s == '-';
        ++s;
    }
    if (*s == '$' || *s == '\xA3' || *s == '\xA4') {
        made = 1;
        ++s;
    }
    for (; s < end; ++s) {
        if (*s >= '0' && *s <= '9') {
            has[n++] = *s;
            ++run;
        } else if (*s == ',' && sep != ';' && point < 0 && run && (commas ? run == 3 : run <= 3)) {
            commas = 1;
            run = 0;
        } else if (*s == '.' && point < 0 && (!commas || run == 3)) {
            point = n;
        } else {
            break;
        }
    }
    if (n == 0 || (commas && point < 0 && run != 3)) {
        goto text_;
    }
    if (point < 0) {
        point = n;
    }
    if ((*s | 0x20) == 'e' && (s[1] == '+' || s[1] == '-') && s + 2 < end) {
        e = atoi (s + 1);
        made = 1;
        for (s += 2; s < end && *s >= '0' && *s <= '9'; ++s) {
        }
    }
    if (*s == '%' && s < end) {
        e -= 2;
        made = 1;
        ++s;
    }
    if (s != end) {
        if (*s == '/' && strspn (s + 1, "0123456789.") == strlen (s + 1)) {
            goto quote;                                     /* (A day, not a fraction) */
        }
        goto text_;
    }
    if (!made && !commas) {
        if (has[0] == '0' && point > 1) {
            goto quote;
        }
        return;
    }
    if (e < -60 || e > 60 || n > TEXT_MAX - 80) {
        return;
    }
    point += e;
    p = has;
    while (point > 1 && n > 1 && *p == '0') {
        ++p;
        --n;
        --point;
    }
    s = text;
    if (neg) {
        *s++ = '-';
    }
    if (point <= 0) {
        *s++ = '0';
        *s++ = '.';
        for (; point; ++point) {
            *s++ = '0';
        }
        point = -1;
    }
    for (e = 0; e < n || e < point; ++e) {
        if (e == point) {
            *s++ = '.';
        }
        *s++ = e < n ? p[e] : '0';
    }
    *s = 0;
    return;

text_:
    if (text[0] != '\'') {
        return;
    }
quote:
    n = strlen (text);
    if (n == TEXT_MAX) {
        over = 1;
    } else {
        s = text;
        memmove (s + 1, s, n + 1);
        *s = '\'';
    }
}


/* The file's cells put in the sheet: 0, or L_* in line amount */
static unsigned char take_csv (void)
{
    static unsigned char c, q, n[3], col;
    static unsigned k, row, was;

    /* What's between its cells, by its first line: a ; or a tab, if there's one for every two commas (they're in text too,
    ** and in some countries' numbers) */
    byte ();
    if (!ended) {
        bufat = 0;
    }
    memset (n, 0, 3);
    q = 0;
    for (k = 0; k < bufn && (c = buf[k]) != '\n'; ++k) {
        if (c == '"') {
            q = !q;
        } else if (!q) {
            if (c == ',') {
                ++n[0];
            } else if (c == ';') {
                ++n[1];
            } else if (c == '\t') {
                ++n[2];
            }
        }
    }
    sep = n[2] && n[2] * 2 >= n[0] ? '\t' : n[1] && n[1] * 2 >= n[0] ? ';' : ',';
    row = col = 0;
    do {
        was = amount;
        c = cell ();
        if (text[strspn (text, " ")]) {
            clean ();
            k = col >= COLS || row >= ROWS ? L_EDGE : over ? L_LONG : 0;
            if (k == 0) {
                lcol = col;
                k = b_put (row, text) < 0 ? L_ROOM : 0;
            }
            if (k) {
                amount = was;
                return k;
            }
        }
        if (c == '\n') {
            col = 0;
            if (row < ROWS) {
                ++row;
            }
        } else if (col < COLS) {
            ++col;
        }
    } while (!ended);
    return 0;
}

/* ---- CSV, written */

static unsigned char cols;              /* What's used of the sheet ... */
static unsigned lines;
static unsigned char some;              /*   and is there a formula in it (1), and a character that isn't ASCII (2) */

static void scan (void)
{
    static unsigned char c;
    static unsigned r;
    register const char* p;

    cols = some = 0;
    lines = 0;
    for (c = 0; c < ncols; ++c) {
        for (r = 0; r < nrows; ++r) {
            lcol = c;
            if (b_look (r)) {
                cols = c + 1;
                if (r >= lines) {
                    lines = r + 1;
                }
                b_typed (c, r);
                if (has[0] == '=') {
                    some |= 1;
                }
                for (p = has; *p; ++p) {
                    if (*p & 0x80) {
                        some |= 2;
                    }
                }
            } else if (lblk == 0) {                         /* (None in the 32 rows) */
                r |= 31;
            }
        }
    }
}

/* A character as UTF-8 */
static void __fastcall__ o_utf (unsigned char c)
{
    if (c == 0xA4) {
        o_str ("\xE2\x82\xAC");
    } else if (c & 0x80) {
        o_ch (0xC0 | c >> 6);
        o_ch (0x80 | c & 0x3F);
    } else {
        o_ch (c);
    }
}

/* The sheet to ofd: amount <> 0: its formulas; or what they come to, as it's shown */
static void give_csv (void)
{
    static unsigned char c, quoted, by;
    static unsigned r;
    static ref f;
    register const char* p;

    scan ();
    by = sep && iscsv (path) ? sep : ',';                   /* (As it was) */
    if (some & 2) {
        o_str ("\xEF\xBB\xBF");                             /* (What a PC tells UTF-8 by) */
    }
    for (r = 0; r < lines; ++r) {
        for (c = 0; c < cols; ++c) {
            if (c) {
                o_ch (by);
            }
            lcol = c;
            if ((f = b_look (r)) == 0) {
                continue;
            }
            if (amount) {
                b_typed (c, r);
                b_fetch (tmp, f, 1);
                p = has;
                if (*p == '\'') {
                    ++p;
                } else if (tmp[0] == K_NUM && strchr (p, '/')) {
                    o_ch ('=');                             /* (2/3: a sum, there) */
                }
            } else {
                p = b_shown (r, 0);
            }
            quoted = *p == ' ' || strchr (p, by) || strchr (p, '"') || (*p && p[strlen (p) - 1] == ' ');
            if (!quoted && !(some & 2)) {
                o_str (p);                                  /* (As it is) */
                continue;
            }
            if (quoted) {
                o_ch ('"');
            }
            for (; *p; ++p) {
                if (*p == '"') {
                    o_ch ('"');
                }
                o_utf (*p);
            }
            if (quoted) {
                o_ch ('"');
            }
        }
        o_ch ('\n');
    }
    flush ();
}

/* ---- The sheet, written */

static void give_cells (void)
{
    static unsigned char c, n;
    static unsigned r;

    o_str ("# sheet 1\n");
    for (c = 0; c < COLS; ++c) {
        if (widths[c] != WIDTH) {
            o_str ("width ");
            o_letters (c);
            o_ch (' ');
            o_num (widths[c]);
            o_ch ('\n');
        }
        if (decimals[c] != FREE) {
            o_str ("format ");
            o_letters (c);
            o_ch (' ');
            o_num (decimals[c]);
            o_ch ('\n');
        }
    }
    for (r = 0; r < nrows; ++r) {
        for (n = 0; n < ncols; ++n) {
            b_typed (n, r);
            if (has[0]) {
                o_letters (n);
                o_num (r + 1);
                o_ch (' ');
                o_str (has);
                o_ch ('\n');
            }
        }
    }
    flush ();
}

/* The file text written, by way of a new one: so the old one's there till the new one's whole */
static unsigned char save (void)
{
    static const char* new;
    static int fd, why;

    new = newname (text);
    if ((fd = open (new, O_WRONLY | O_CREAT | O_TRUNC)) < 0) {
        goto wrong;
    }
    flush ();
    ofd = fd;
    owrong = 0;
    if (iscsv (text)) {
        give_csv ();
    } else {
        give_cells ();
    }
    ofd = 1;
    if (close (fd) < 0 || owrong) {
        why = _oserror;
        remove (new);
        _oserror = why;
        goto wrong;
    }
    remove (text);
    if (rename (new, text) != 0) {
        goto wrong;
    }
    if (iscsv (text) && path[0] && !iscsv (path)) {
        return R_COPY;
    }
    strcpy (path, text);
    saved = ver;
    return R_OK;

wrong:
    said = saying ("not saved: ", "", _stroserror (_oserror));
    return R_SAID;
}

static const char help[] =
    "\033[2J\033[H"
    " sheet: a small spreadsheet\n\n"
    " Type text, a number (4.99, 2/3) or a\n"
    " formula (=B2*C2).  A ' first: text.\n"
    " Enter, Tab, Up, Down keep it; Esc not\n"
    " Enter or F2: change what's there\n"
    " Delete: empty it\n"
    " Arrows, PgUp, PgDn, Home, End: move\n"
    " / menu: copy, fill, rows, columns ...\n"
    " ^Z: undo   ^Y: redo\n"
    " ^O: save as, or NAME.csv   ^X: end\n"
    " + - * / % ^   = <> < > <= >=\n"
    " sum(B2:B9) average min max count\n"
    " if(B2 > 9, \"many\", \"few\") and or not\n"
    " round(B2, 2) abs sqrt log sin ...\n"
    " Copied, B2 moves on; $B$2 doesn't\n"
    " #div0     divided by 0\n"
    " #circle   it needs itself\n"
    " #text     a sum with text\n"
    " #name     no such function\n"
    " #formula  it can't be read\n"
    " #num      no answer: log(0)\n"
    " #big      a number too long\n"
    " #ref      its cell was taken out";

unsigned char __fastcall__ files (unsigned char what)
{
    switch (what) {
        case A_HELP:
            o_str (help);
            break;
        case A_KIND:
            scan ();
            return iscsv (text) && some & 1;
        case A_READ:
            return take_csv ();
        case A_PRINT:
            give_csv ();
            break;
        default:
            return save ();
    }
    return R_OK;
}

unsigned kin (void)
{
    return KIN;
}
