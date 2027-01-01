/*
** screen.c - sheet on the screen: the chosen cell and what's typed in it on the first line, the columns' letters, the grid,
** and a line for messages and questions.  It's drawn a row at a time, and only the rows that a change reached: on a slow
** line a move is two rows.  Text longer than its column goes on over the empty cells after it.
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include "sheet.h"

#pragma static-locals (on)

#define LEFT        4           /* A row's number, and a space */
#define TOP         2           /* The first line, and the letters */
#define SCROLL      4           /* This many rows on: the terminal scrolls; further: the grid's drawn */
#define TYPED       6           /* Where what's typed starts */
#define CTRL(c)     ((c) & 0x1F)
#define new         line                    /* The new file's name: NAME.new */
#define NONE        0xFF
#define ENTER       13
#define ESC         27

static unsigned char W, H, rows;        /* The screen, and how many rows of the grid it shows */
static unsigned char cc, lc, rc;        /* The column of the chosen cell, and the first and last that are shown */
static unsigned char run;               /* Where a run of Tabs started, for Enter to go back to (NONE: there's none) */
static unsigned cr, tr;                 /* Its row (from 0), and the first shown */
static unsigned char changed;           /* <> 0: not saved */
typedef char scr_size[sizeof (struct stat) <= 64 ? 1 : -1];

/* The screen's own texts, past the BSS (bank.s): sheet -p, which has no screen, has a long list of arguments there */
extern struct {
    char        text[TEXT_MAX + 1];     /* What's typed */
    char        has[TEXT_MAX + 1];      /* What a cell has (typed's) */
    char        path[HY_PATH_MAX + 1];  /* The file ("": it has no name yet) */
    struct stat info;
    char        end;
} scr;
#define text        scr.text
#define has         scr.has
#define path        scr.path
static const char* said;                /* The message (0: none) */
static unsigned char gap;               /* Blanks still to be written: a line's last ones aren't */
static unsigned shown;                  /* The first row, as the grid was drawn */
static int ctl, keys;                   /* /dev/consctl, and /dev/cons, raw */

#define o_rev()     o_str ("\033[7m")
#define o_norm()    o_str ("\033[27m")

static void o_num (unsigned n)
{
    char b[6];

    o_str (utoa (n, b, 10));
}

/* The cursor to row r, column c (from 0) */
static void __fastcall__ o_at (unsigned char r, unsigned char c)
{
    o_str ("\033[");
    o_num (r + 1);
    o_ch (';');
    o_num (c + 1);
    o_ch ('H');
}

/* n blanks; they're written when there's something after them */
#define blanks(n)   (gap += (n))

static void spaces (void)
{
    for (; gap; --gap) {
        o_ch (' ');
    }
}

/* The line's rest made empty */
static void o_eol (void)
{
    gap = 0;
    o_str ("\033[K");
}

/* At most n characters of s, and blanks to n */
static void __fastcall__ o_field (register const char* s, unsigned char n)
{
    if (*s) {
        spaces ();
        for (; *s && n; --n) {
            o_ch (*s++);
        }
    }
    blanks (n);
}

/* ---- The grid */

/* The cell at column c and row r: its text as typed, in has */
static void __fastcall__ typed (unsigned char c, unsigned r)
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

/* The last column that fits, from lc */
static void fit (void)
{
    unsigned char x;

    x = LEFT + widths[lc];
    for (rc = lc; rc < COLS - 1 && x + widths[rc + 1] <= W; ++rc) {
        x += widths[rc + 1];
    }
}

static void o_letters (unsigned char c)
{
    char b[3];

    o_str (letters (b, c));
}

static void heads (void)
{
    unsigned char c, w, x;

    o_at (1, 0);
    o_rev ();
    blanks (LEFT);
    x = LEFT;
    for (c = lc; c <= rc; ++c) {
        w = widths[c];
        if (w > W - LEFT) {
            w = W - LEFT;
        }
        x += w;
        blanks (w >> 1);
        spaces ();
        o_letters (c);
        blanks (w - (w >> 1) - 1 - (c >= 26));
    }
    blanks (W - 1 > x ? W - 1 - x : 0);
    spaces ();
    o_norm ();
    o_eol ();
}

/* Row r, if it's shown */
static void __fastcall__ row (unsigned r)
{
    unsigned char c, w, n;
    const char* s;
    const char* rest;                                       /* What's left of a text wider than its column */

    if (r < tr || r >= tr + rows) {
        return;
    }
    o_at (TOP + (r - tr), 0);
    if (r >= ROWS) {
        o_eol ();
        return;
    }
    blanks (r < 9 ? 2 : r < 99 ? 1 : 0);
    spaces ();
    o_num (r + 1);
    blanks (1);
    rest = "";
    for (c = lc; c <= rc; ++c) {
        w = widths[c];
        if (w > W - LEFT) {
            w = W - LEFT;
        }
        lcol = c;
        s = show (r, w - 1);
        if (c == cc && r == cr) {
            spaces ();
            o_rev ();
        }
        if (*s == 0) {
            n = strlen (rest);
            o_field (rest, w);
            rest += n < w ? n : w;
        } else {
            rest = "";
            n = strlen (s);
            if (vt == V_NUM) {
                blanks (w - 1 - n);
                o_field (s, w);
                gap = 1;
            } else if (n < w) {
                o_field (s, w);
            } else {
                lcol = c + 1;
                if (c < COLS - 1 && look (r) == 0) {        /* (Over the empty cells after it) */
                    o_field (s, w);
                    rest = s + w;
                } else {
                    o_field (s, w - 1);
                    blanks (1);
                }
            }
        }
        if (c == cc && r == cr) {
            spaces ();
            o_norm ();
        }
    }
    o_eol ();
}

static void grid (void)
{
    unsigned char k;

    shown = tr;
    for (k = 0; k < rows; ++k) {
        row (tr + k);
    }
}

/* The first line: the chosen cell, what's in it, the file */
static void top (void)
{
    unsigned char n;
    const char* s;

    s = path;
    if (*s == 0) {
        s = "no name";
    }
    n = strlen (s);
    if (n > W / 3) {
        s += n - W / 3;
        n = W / 3;
    }
    if (changed) {
        n += 9;
    }
    o_at (0, 0);
    o_ch (' ');
    o_letters (cc);
    o_num (cr + 1);
    o_eol ();
    o_at (0, TYPED);
    typed (cc, cr);
    o_field (has, W - TYPED - 3 - n);
    o_eol ();
    o_at (0, W - 1 - n);
    o_str (s);
    if (changed) {
        o_str (", changed");
    }
}

/* The last line: the message, or what there is to do */
static void last (void)
{
    o_at (H - 1, 0);
    o_ch (' ');
    o_field (said ? said : "Type to fill it in  / menu  ? help", W - 2);
    o_eol ();
}

/* The window's size (consctl's size line), and all of it drawn */
static void draw (void)
{
    int fd, n;
    register char* p;

    W = 80;
    H = 24;
    if ((fd = open ("/dev/consctl", O_RDONLY)) >= 0) {
        if ((n = read (fd, has, TEXT_MAX)) > 0) {
            has[n] = 0;
            for (p = has; *p; ++p) {
                if (strncmp (p, "size ", 5) == 0) {
                    W = atoi (p + 5);
                    H = atoi (strchr (p + 5, ' ') + 1);
                    break;
                }
            }
        }
        close (fd);
    }
    if (W < 20 || H < 5) {
        W = 80;
        H = 24;
    }
    rows = H - TOP - 1;
    o_str ("\033[?25l\033[2J");
    while (fit (), cc > rc) {
        ++lc;
    }
    if (cr >= tr + rows) {
        tr = cr - rows + 1;
    }
    top ();
    heads ();
    grid ();
    last ();
}

/* The cell at column c and row r chosen */
static void __fastcall__ choose (unsigned char c, unsigned r)
{
    unsigned was;
    unsigned char l, k;
    int d;

    was = cr;
    l = lc;
    cc = c;
    cr = r;
    if (cc < lc) {
        lc = cc;
    }
    while (fit (), cc > rc) {
        ++lc;
    }
    if (cr < tr) {
        tr = cr;
    } else if (cr >= tr + rows) {
        tr = cr - rows + 1;
    }
    if (l != lc) {
        heads ();
    }
    d = tr - shown;
    if (l != lc || d > SCROLL || d < -SCROLL) {
        grid ();
    } else {
        if (d) {                                            /* A few rows on: the terminal moves the others */
            shown = tr;
            o_str ("\033[3;");
            o_num (TOP + rows);
            o_ch ('r');
            l = d > 0;
            k = l ? d : -d;
            o_at (l ? TOP + rows - 1 : TOP, 0);
            for (r = k; r; --r) {
                o_str (l ? "\n" : "\033M");
            }
            o_str ("\033[r");
            r = l ? tr + rows - k : tr;
            for (; k; --k, ++r) {
                if (r != cr) {
                    row (r);
                }
            }
        }
        row (was);
        if (was != cr) {
            row (cr);
        }
    }
    top ();
}

/* ---- Keys */

/* A key.  HY_KEY_RESIZE: the screen's been drawn again */
static unsigned char key (void)
{
    unsigned char c;

    flush ();
    while (read (keys, &c, 1) != 1) {                       /* (Ctrl-C ends a read, and is passed over) */
        if (_oserror != HY_E_INTR) {
            hy_exits ("hangup");                            /* (Its window's gone) */
        }
    }
    if (c == HY_KEY_RESIZE) {
        draw ();
    }
    return c;
}

/* s typed, or changed, on the first line (y 0) or the last (1), from column x: the key that ended it (Enter, Tab, an arrow
** up or down, or Esc) */
static unsigned char __fastcall__ input (char* s, unsigned char max, unsigned char y, unsigned char x)
{
    unsigned char len, at, from, room, c;

    len = at = strlen (s);
    from = 0;
    o_str ("\033[?25h");
    for (;;) {
        room = W - x - 1;
        if (at < from) {
            from = at;
        } else if (at - from > room) {
            from = at - room;
        }
        o_at (y ? H - 1 : 0, x);
        for (c = from; c < len && c - from < room; ++c) {
            o_ch (s[c]);
        }
        o_eol ();
        o_at (y ? H - 1 : 0, x + at - from);
more:
        switch (c = key ()) {
            case ESC:
            case ENTER:
            case '\t':
            case HY_KEY_UP:
            case HY_KEY_DOWN:
                o_str ("\033[?25l");
                return c;
            case HY_KEY_LEFT:
                if (at) {
                    --at;
                }
                break;
            case HY_KEY_RIGHT:
                if (at < len) {
                    ++at;
                }
                break;
            case HY_KEY_HOME:
                at = 0;
                break;
            case HY_KEY_END:
                at = len;
                break;
            case CTRL ('U'):
                s[len = at = 0] = 0;
                break;
            case 8:
            case 127:
                if (at == 0) {
                    break;
                }
                --at;
            case HY_KEY_DEL:
                if (at < len) {
                    memmove (s + at, s + at + 1, len - at);
                    --len;
                }
                break;
            default:
                if ((c >= ' ' && c < 127 || c >= 0xA0) && len < max) {
                    memmove (s + at + 1, s + at, len + 1 - at);
                    s[at++] = c;
                    if (at == ++len && at - from <= room) { /* (At its end: only that) */
                        o_ch (c);
                        goto more;
                    }
                }
        }
    }
}

/* q asked on the last line, and an answer typed, s as it starts: 0: none (Esc, or nothing typed) */
static unsigned char __fastcall__ prompt (const char* q, char* s, unsigned char max)
{
    unsigned char c;

    said = q;
    last ();
    c = input (s, max, 1, strlen (q) + 2);
    said = 0;
    last ();
    return c == ENTER && *s;
}

/* q asked, and a key pressed (a small letter) */
static unsigned char __fastcall__ ask (const char* q)
{
    unsigned char c;

    said = q;
    last ();
    while ((c = key ()) == HY_KEY_RESIZE) {
    }
    said = 0;
    last ();
    return c >= 'A' && c <= 'Z' ? c | 0x20 : c;
}

static unsigned told;                   /* When working out started; 0: it's been said */

void busy (void)
{
    if (told && (int) (hy_ticks () - told) > HY_TICK_HZ / 2) {
        told = 0;
        said = "Working it out ...";
        last ();
        flush ();
        said = 0;
    }
}

/* ---- What's done */

/* text put in the chosen cell, and what comes of it shown (but for its own row: choose does that).  0: it's to be changed
** (said why) */
static unsigned char fill (void)
{
    static const char* const why[] = { "No such function: Enter to change it", "That can't be read: Enter to change it" };
    unsigned r;
    unsigned char c, e, k;
    ref f;

    ++gen;
    lcol = cc;
    if (put (cr, text) < 0) {
        said = "No room for any more";
        return 0;
    }
    changed = 1;
    told = hy_ticks () | 1;
    work ();
    if (told == 0) {                                        /* (The message: gone again) */
        last ();
    }
    lcol = cc;
    if ((f = look (cr)) != 0) {
        value (f);
        e = *vp;
        if (vt == V_ERR && (e == E_NAME || e == E_FORMULA) && *text == '=') {
            said = why[e == E_FORMULA];
        }
    }
    for (k = 0; k < rows; ++k) {                            /* The rows something changed in (but this one: choose's) */
        r = tr + k;
        if (r == cr) {
            continue;
        }
        for (c = lc; c <= rc; ++c) {
            lcol = c;
            if ((f = look (r)) != 0 && ((struct cell*) at (f))->chg == gen) {
                row (r);
                break;
            }
        }
    }
    return said == 0;
}

/* On to the next column */
static void tab (void)
{
    if (run == NONE) {
        run = cc;
    }
    if (cc < COLS - 1) {
        choose (cc + 1, cr);
    }
}

/* The chosen cell typed in: text as it starts.  Then on, by the key that ended it */
static void change (void)
{
    unsigned char c;

    o_at (0, TYPED);
    o_eol ();
    c = input (text, TEXT_MAX, 0, TYPED);
    if (c == ESC) {
        top ();
        return;
    }
    typed (cc, cr);
    if (strcmp (text, has) != 0 && !fill ()) {
        choose (cc, cr);
    } else if (c == '\t') {
        tab ();
    } else if (c == HY_KEY_UP) {
        run = NONE;
        choose (cc, cr ? cr - 1 : 0);
    } else {
        c = c == ENTER && run != NONE ? run : cc;
        run = NONE;
        choose (c, cr < ROWS - 1 ? cr + 1 : cr);
    }
}

/* The sheet written to its file (as <> 0: its name asked first), by way of a new one: 0: not done (said why) */
static unsigned char __fastcall__ save (unsigned char as)
{
    unsigned char c, n;
    unsigned r;
    int fd;
    char* p;

    if (as || path[0] == 0) {
        strcpy (text, path);
        if (!prompt ("Save it as:", text, HY_PATH_MAX) ||
            (strcmp (text, path) && stat (text, &scr.info) == 0 && ask ("It's there already: replace it? (y, n)") != 'y')) {
            return 0;
        }
        strcpy (path, text);
    }
    strcpy (new, path);
    p = strrchr (new, '/');
    p = p ? p + 1 : new;
    if (strlen (p) > 27) {
        p[27] = 0;
    }
    strcat (new, ".new");
    said = "Saving ...";
    last ();
    said = 0;
    flush ();
    if ((fd = open (new, O_WRONLY | O_CREAT | O_TRUNC)) < 0) {
        goto wrong;
    }
    ofd = fd;
    owrong = 0;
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
            typed (n, r);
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
    ofd = 1;
    if (close (fd) < 0 || owrong) {
        r = _oserror;
        remove (new);
        _oserror = r;
        goto wrong;
    }
    remove (path);
    if (rename (new, path) != 0) {
        goto wrong;
    }
    changed = 0;
    said = "Saved";
    top ();
    return 1;

wrong:
    said = saying ("not saved: ", "", _stroserror (_oserror));
    return 0;
}

/* <> 0: it's to end */
static unsigned char quit (void)
{
    unsigned char c;

    if (!changed) {
        return 1;
    }
    c = ask ("Save it first? (y, n)");
    return c == 'n' || (c == 'y' && save (0));
}

/* The keys and the formulas.  The text has its place here only till the start moves it to a bank (cells_init): then it's the
** work areas' (over) */
union over over = {
    "\033[2J\033[H"
    " sheet: a small spreadsheet\n\n"
    " Type text, a number (4.99, 2/3) or a\n"
    " formula (=B2*C2).  A ' first: text.\n"
    " Enter, Tab, Up, Down keep it; Esc not\n"
    " Enter or F2: change what's there\n"
    " Delete: empty it\n"
    " Arrows, PgUp, PgDn, Home, End: move\n"
    " / menu: Save, Go to a cell, Quit\n"
    " ^O: save as   ^X: end\n\n"
    " + - * / % ^   = <> < > <= >=\n"
    " sum(B2:B9) average min max count\n"
    " if(B2 > 9, \"many\", \"few\") and or not\n"
    " round(B2, 2) abs sqrt log sin ...\n\n"
    " #div0     divided by 0\n"
    " #circle   it needs itself\n"
    " #text     a sum with text\n"
    " #name     no such function\n"
    " #formula  it can't be read\n"
    " #num      no answer: log(0)\n"
    " #big      a number too long"
};

static void help (void)
{
    setbank (banks[0]);
    o_str ((char*) HY_BANK_WINDOW + HELP);
    while (key () == HY_KEY_RESIZE) {
    }
    draw ();
}

/* The keys, till it's to end.  name: the file ("": none) */
void screen (const char* name)
{
    unsigned char c;

    strcpy (path, name);
    run = NONE;
    nointr ();
    ctl = open ("/dev/consctl", O_WRONLY);                  /* (Kept open: the keys raw till it's closed) */
    write (ctl, "rawon", 5);
    keys = open ("/dev/cons", O_RDONLY);
    draw ();
    for (;;) {
        c = key ();
        if (said && c != HY_KEY_RESIZE) {
            said = 0;
            last ();
        }
        if (c >= HY_KEY_UP && c < 0xA0 && c != HY_KEY_F2) {
            run = NONE;
        }
        switch (c) {
            case HY_KEY_RESIZE:
                break;
            case HY_KEY_UP:
                if (cr) {
                    choose (cc, cr - 1);
                }
                break;
            case HY_KEY_DOWN:
                if (cr < ROWS - 1) {
                    choose (cc, cr + 1);
                }
                break;
            case HY_KEY_LEFT:
                if (cc) {
                    choose (cc - 1, cr);
                }
                break;
            case '\t':
                tab ();
                break;
            case HY_KEY_RIGHT:
                if (cc < COLS - 1) {
                    choose (cc + 1, cr);
                }
                break;
            case HY_KEY_PGUP:
                tr = tr > rows ? tr - rows : 0;
                choose (cc, cr > rows ? cr - rows : 0);
                break;
            case HY_KEY_PGDN:
                if (tr + rows < ROWS) {
                    tr += rows;
                }
                choose (cc, cr + rows < ROWS ? cr + rows : ROWS - 1);
                break;
            case HY_KEY_HOME:                                 /* The row's start, then the sheet's */
                choose (0, cc ? cr : 0);
                break;
            case HY_KEY_END:                                 /* The last column that's used, then the last row */
                c = ncols ? ncols - 1 : 0;
                choose (c, cc == c && nrows ? nrows - 1 : cr);
                break;
            case 8:
            case 127:
            case HY_KEY_DEL:
                typed (cc, cr);
                if (has[0]) {
                    text[0] = 0;
                    fill ();
                    choose (cc, cr);
                }
                break;
            case ENTER:
            case HY_KEY_F2:
                typed (cc, cr);
                strcpy (text, has);
                change ();
                break;
            case CTRL ('L'):
                draw ();
                break;
            case '?':
            case HY_KEY_F1:
                help ();
                break;
            case '/':
                c = ask ("Save   Go to   Quit");
                if (c == 'g') {
                    text[0] = 0;
                    if (prompt ("Go to:", text, 7)) {
                        if (cellname (text) != 0) {
                            run = NONE;
                            choose (lcol, lrow);
                        } else {
                            said = "That isn't a cell: A1 to AZ999";
                        }
                    }
                    break;
                }
                if (c == 's') {
                    save (0);
                    break;
                }
                if (c != 'q') {
                    break;
                }
            case CTRL ('X'):
                if (quit ()) {
                    o_str ("\033[?25h\033[2J\033[H");
                    flush ();
                    write (ctl, "rawoff", 6);
                    return;
                }
                break;
            case CTRL ('O'):
            case CTRL ('S'):
                save (c == CTRL ('O'));
                break;
            default:
                if (c > ' ' && c < 127 || c >= 0xA0) {
                    text[0] = c;
                    text[1] = 0;
                    change ();
                }
        }
        if (said) {
            last ();
        }
    }
}
