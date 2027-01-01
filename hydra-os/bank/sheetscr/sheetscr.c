/*
** sheetscr.c - sheet on the screen: the chosen cell and what's typed in it on the first line, the columns' letters, the
** grid, and a line for messages and questions.  It's drawn a row at a time, and only the rows that a change reached: on a
** slow line a move is two rows.  Text longer than its column goes on over the empty cells after it.
**   A bank program of sheet's (../../programs/sheet/sheet.h: its memory, and the b_ functions).  What a key or the menu
** changes is sheetops's work (act), and sheetio's; this asks for what it needs, and shows what came of it.
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include "../../programs/sheet/sheet.h"

#pragma static-locals (on)

#define LEFT        4           /* A row's number, and a space */
#define TOP         2           /* The first line, and the letters */
#define SCROLL      4           /* This many rows on: the terminal scrolls; further: the grid's drawn */
#define TYPED       6           /* Where what's typed starts */
#define CTRL(c)     ((c) & 0x1F)
#define NONE        0xFF
#define ENTER       13
#define ESC         27

static unsigned char W, H, rows;        /* The screen, and how many rows of the grid it shows */
static unsigned char run;               /* Where a run of Tabs started, for Enter to go back to (NONE: there's none) */
static unsigned tr;                     /* The first row shown */
static unsigned char hc1, hc2;          /* The cells that are lit: the chosen one, or a block that's being marked */
static unsigned hr1, hr2;
static unsigned char marking;           /* <> 0: from here to the chosen cell ... */
static unsigned char mc;
static unsigned mr;
static unsigned char gap;               /* Blanks still to be written: a line's last ones aren't */
static unsigned drawn;                  /* The first row, as the grid was drawn ... */
static unsigned char stale;             /*   <> 0: all of it's to be drawn again */
static int ctl, keys;                   /* /dev/consctl, and /dev/cons, raw */
static char q[40];                      /* A question */
#define changed     (ver != saved)

#define o_rev()     o_str ("\033[7m")
#define o_norm()    o_str ("\033[27m")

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

/* The last column that fits, from lc */
static void fit (void)
{
    unsigned char x;

    x = LEFT + widths[lc];
    for (rc = lc; rc < COLS - 1 && x + widths[rc + 1] <= W; ++rc) {
        x += widths[rc + 1];
    }
}

/* Which cells are lit */
static void light (void)
{
    hc1 = hc2 = cc;
    hr1 = hr2 = cr;
    if (marking) {
        if (mc < cc) {
            hc1 = mc;
        } else {
            hc2 = mc;
        }
        if (mr < cr) {
            hr1 = mr;
        } else {
            hr2 = mr;
        }
    }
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
    unsigned char c, w, n, lit;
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
        s = b_shown (r, w - 1);
        lit = c >= hc1 && c <= hc2 && r >= hr1 && r <= hr2;
        if (lit) {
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
                if (c < COLS - 1 && b_look (r) == 0) {      /* (Over the empty cells after it) */
                    o_field (s, w);
                    rest = s + w;
                } else {
                    o_field (s, w - 1);
                    blanks (1);
                }
            }
        }
        if (lit) {
            spaces ();
            o_norm ();
        }
    }
    o_eol ();
}

/* Rows a to b, those that are shown */
static void __fastcall__ rowsof (unsigned a, unsigned b)
{
    unsigned char k;

    for (k = 0; k < rows; ++k) {
        if (tr + k >= a && tr + k <= b) {
            row (tr + k);
        }
    }
}

static void grid (void)
{
    drawn = tr;
    stale = 0;
    rowsof (0, 0xFFFF);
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
    o_letters (hc1);
    o_num (hr1 + 1);
    if (marking) {
        o_ch (':');
        o_letters (hc2);
        o_num (hr2 + 1);
        o_eol ();
    } else {
        o_eol ();
        o_at (0, TYPED);
        b_typed (cc, cr);
        o_field (has, W - TYPED - 3 - n);
        o_eol ();
    }
    o_at (0, W - 1 - n);
    o_str (s);
    if (changed) {
        o_str (", changed");
    }
}

/* s on the last line but n */
static void __fastcall__ o_line (const char* s, unsigned char n)
{
    o_at (H - 1 - n, 0);
    o_ch (' ');
    o_field (s, W - 2);
    o_eol ();
}

/* The last line: the message, or what there is to do */
static void last (void)
{
    o_line (said ? said : "Type to fill it in  / menu  ? help", 0);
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
    utoa (H, q, 10);
    strcat (strcat (strcpy (last1, "\033["), q), ";1H");
    o_str ("\033[?25l\033[2J");
    while (fit (), cc > rc) {
        ++lc;
    }
    if (cr >= tr + rows) {
        tr = cr - rows + 1;
    }
    light ();
    top ();
    heads ();
    grid ();
    last ();
}

/* The cell at column c and row r chosen */
static void __fastcall__ choose (unsigned char c, unsigned r)
{
    unsigned was, a, b;
    unsigned char l, k;
    int d;

    was = cr;
    l = lc;
    a = b = r;
    if (marking) {                                          /* (The rows that are lit, or aren't now, or otherwise) */
        a = hr1;
        b = hr2;
        if (c == cc) {
            a = b = was;
        }
        if (r < a) {
            a = r;
        }
        if (r > b) {
            b = r;
        }
    }
    cc = c;
    cr = r;
    light ();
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
    d = tr - drawn;
    if (stale || l != lc || d > SCROLL || d < -SCROLL) {
        grid ();
    } else {
        if (d) {                                            /* A few rows on: the terminal moves the others */
            drawn = tr;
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
        if (a == b && was != cr) {
            row (was);
        }
        rowsof (a, b);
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
** up or down, or Esc).  On the last line s is an answer offered: what's typed first takes its place, unless another key was
** pressed before it, to change it */
static unsigned char __fastcall__ input (char* s, unsigned char max, unsigned char y, unsigned char x)
{
    unsigned char len, at, from, room, c, offered;

    offered = y;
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
                if (c < ' ' || c >= 127 && c < 0xA0) {
                    continue;
                }
                if (offered) {
                    s[len = at = from = 0] = 0;
                }
                if (len < max) {
                    memmove (s + at + 1, s + at, len + 1 - at);
                    s[at++] = c;
                    if (at == ++len && at - from <= room && !offered) { /* (At its end: only that) */
                        o_ch (c);
                        goto more;
                    }
                }
        }
        offered = 0;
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

/* ---- What's done */

/* A change made (A_*), and what comes of it shown, but for the chosen cell's own row: choose does that.  0: done; or not
** (said why) */
static unsigned char __fastcall__ make (unsigned char what)
{
    static const char* const why[] = { 0, "No room for any more", "It'd go past the sheet's edge",
        "A formula would be too long", "Nothing to undo", "No such function: Enter to change it",
        "That can't be read: Enter to change it", 0, "No room: some cells are lost" };
    unsigned r;
    unsigned char k, n;

    n = act (what);
    if (told == 0) {                                        /* (Its message: gone again) */
        last ();
    }
    if (n && n != R_SAID) {
        said = why[n];
    }
    if (n == R_NONE) {
        return n;
    }
    if (relaid || gor < tr || gor >= tr + rows) {           /* (All of it, then) */
        stale = 1;
        return n;
    }
    for (k = 0; k < rows; ++k) {
        r = tr + k;
        if (r != cr && (r >= first && r <= final || b_altered (r))) {
            row (r);
        }
    }
    return n;
}

/* The same, by the menu: and to the cell that's the change's */
static void __fastcall__ change (unsigned char what)
{
    if (make (what) == R_NONE) {
        return;
    }
    run = NONE;
    choose (goc, gor);
    if (relaid) {
        heads ();
    }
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
static void type (void)
{
    unsigned char c;

    o_at (0, TYPED);
    o_eol ();
    c = input (text, TEXT_MAX, 0, TYPED);
    if (c == ESC) {
        top ();
        return;
    }
    b_typed (cc, cr);
    if (strcmp (text, has) != 0 && make (A_PUT)) {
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

/* s said, as what it says is done */
static void __fastcall__ wait (const char* s)
{
    said = s;
    last ();
    said = 0;
    flush ();
}

/* The sheet written to its file (as <> 0: its name asked first): 0: not done (said why) */
static unsigned char __fastcall__ save (unsigned char as)
{
    static struct stat info;
    unsigned char c;

    strcpy (text, path);
    if ((as || text[0] == 0) && (!prompt ("Save it as:", text, HY_PATH_MAX) ||
        (strcmp (text, path) && stat (text, &info) == 0 && ask ("It's there already: replace it? (y, n)") != 'y'))) {
        return 0;
    }
    if (act (A_KIND)) {
        if ((c = ask ("CSV: Formulas  Values")) != 'f' && c != 'v') {
            return 0;
        }
        amount = c == 'f';
    }
    wait ("Saving ...");
    c = act (A_SAVE);
    if (c != R_SAID) {
        said = c ? "Saved, as a copy: the sheet keeps its name" : "Saved";
        top ();
    }
    return c == R_OK;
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

/* Another sheet in this one's place */
static void open_ (void)
{
    if (!quit ()) {
        return;
    }
    text[0] = 0;
    if (prompt ("Open:", text, HY_PATH_MAX)) {
        wait ("Opening ...");
        act (A_OPEN);
        if (relaid) {
            tr = 0;
            run = NONE;
        }
        draw ();
    }
}

static void help (void)
{
    act (A_HELP);
    while (key () == HY_KEY_RESIZE) {
    }
    draw ();
}

/* ---- The menu */

/* Key c, if it's one that moves: 0: it isn't */
static unsigned char __fastcall__ moves (unsigned char c)
{
    switch (c) {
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
        case HY_KEY_HOME:                                   /* The row's start, then the sheet's */
            choose (0, cc ? cr : 0);
            break;
        case HY_KEY_END:                                    /* The last column that's used, then the last row */
            c = ncols ? ncols - 1 : 0;
            choose (c, cc == c && nrows ? nrows - 1 : cr);
            break;
        default:
            return 0;
    }
    run = NONE;
    return 1;
}

/* s said, and the cell moved to: 0: Esc */
static unsigned char __fastcall__ point (const char* s)
{
    unsigned char c;

    said = s;
    last ();
    do {
        c = key ();
    } while (moves (c) || (c != ENTER && c != ESC));
    said = 0;
    last ();
    return c == ENTER;
}

/* s said, and a block marked from the chosen cell on (bc1 ...), which is chosen again after it: 0: Esc */
static unsigned char __fastcall__ mark (const char* s)
{
    unsigned char c;

    marking = 1;
    mc = cc;
    mr = cr;
    top ();
    c = point (s);
    marking = 0;
    bc1 = hc1;
    bc2 = hc2;
    br1 = hr1;
    br2 = hr2;
    choose (mc, mr);
    rowsof (br1, br2);
    return c;
}

/* text's number to count, lo to hi: 0: it isn't one (said) */
static unsigned char __fastcall__ number (unsigned char lo, unsigned hi)
{
    amount = atoi (text);
    if (text[0] >= '0' && text[0] <= '9' && amount >= lo && amount <= hi) {
        return 1;
    }
    strcpy (q, "From ");
    utoa (lo, q + 5, 10);
    strcat (q, " to ");
    utoa (hi, q + strlen (q), 10);
    said = q;
    return 0;
}

/* Rows or columns put in, or taken out (out <> 0): which, and how many */
static void __fastcall__ lines (unsigned char out)
{
    unsigned char c;

    c = ask (out ? "Delete: Row  Column  Block" : "Insert: Row  Column");
    if (out && c == 'b') {
        if (mark ("Empty from here to: arrows, then Enter")) {
            change (A_EMPTY);
        }
        return;
    }
    if (c == 'r' || c == 'c') {
        strcpy (text, "1");
        if (prompt (c == 'r' ? "How many rows?" : "How many columns?", text, 3) && number (1, c == 'r' ? ROWS : COLS)) {
            change ((out ? A_DELROW : A_INSROW) + (c == 'c'));
        }
    }
}

/* The chosen column's width, or its decimals */
static void __fastcall__ setting (unsigned char places)
{
    strcpy (q, places ? "Decimal places in " : "Width of ");
    letters (q + strlen (q), cc);
    strcat (q, places ? " (or all):" : ":");
    amount = places ? decimals[cc] : widths[cc];
    if (amount == FREE) {
        strcpy (text, "all");
    } else {
        utoa (amount, text, 10);
    }
    if (prompt (q, text, 3)) {
        if (places && (text[0] | 0x20) == 'a') {
            amount = FREE;
        } else if (!number (places ? 0 : 3, places ? 9 : 99)) {
            return;
        }
        change (places ? A_PLACES : A_WIDTH);
    }
}

static unsigned char menu (void)
{
    unsigned char c;

    o_line ("Open  Save  Copy  Fill  Insert  Delete", 1);
    c = ask ("Undo  Redo  Width  Places  Go to  Quit");
    row (tr + rows - 1);
    switch (c) {
        case 'o':
            open_ ();
            break;
        case 's':
            save (0);
            break;
        case 'c':
            if (mark ("Copy from here to: arrows, then Enter") && point ("Copy it to: arrows, then Enter")) {
                change (A_COPY);
            }
            break;
        case 'f':
            if (!mark ("Fill from here to: arrows, then Enter")) {
                break;
            }
            c = bc1 == bc2 ? 'd' : br1 == br2 ? 'r' : ask ("Fill: Down  Right");
            if (c == 'd' || c == 'r') {
                change (c == 'd' ? A_DOWN : A_RIGHT);
            }
            break;
        case 'i':
        case 'd':
            lines (c == 'd');
            break;
        case 'u':
        case 'r':
            change (c == 'u' ? A_UNDO : A_REDO);
            break;
        case 'w':
        case 'p':
            setting (c == 'p');
            break;
        case 'g':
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
        case 'q':
            return quit ();
    }
    return 0;
}

unsigned kin (void)
{
    return KIN;
}

/* The screen set up and drawn.  name: the file ("": none) */
void __fastcall__ screen (const char* name)
{
    strcpy (path, name);
    run = NONE;
    nointr ();
    ctl = open ("/dev/consctl", O_WRONLY);                  /* (Kept open: the keys raw till it's closed) */
    write (ctl, "rawon", 5);
    keys = open ("/dev/cons", O_RDONLY);
    draw ();
    flush ();
}

/* The keys, till it's to end */
void typing (void)
{
    unsigned char c;

    if (keys == 0) {                                        /* (It was given up since, and loaded again) */
        screen (path);
    }
    for (;;) {
        c = key ();
        if (said && c != HY_KEY_RESIZE) {
            said = 0;
            last ();
        }
        if (!moves (c)) {
            switch (c) {
                case HY_KEY_RESIZE:
                    break;
                case '\t':
                    tab ();
                    break;
                case 8:
                case 127:
                case HY_KEY_DEL:
                    run = NONE;
                    text[0] = 0;
                    make (A_PUT);
                    choose (cc, cr);
                    break;
                case ENTER:
                case HY_KEY_F2:
                    b_typed (cc, cr);
                    strcpy (text, has);
                    type ();
                    break;
                case CTRL ('L'):
                    draw ();
                    break;
                case CTRL ('Z'):
                case CTRL ('Y'):
                    change (c == CTRL ('Z') ? A_UNDO : A_REDO);
                    break;
                case '?':
                case HY_KEY_F1:
                    help ();
                    break;
                case CTRL ('O'):
                case CTRL ('S'):
                    save (c == CTRL ('O'));
                    break;
                case '/':
                case CTRL ('X'):
                    if (c == '/' ? menu () : quit ()) {
                        o_str ("\033[?25h\033[2J\033[H");
                        flush ();
                        write (ctl, "rawoff", 6);
                        return;
                    }
                    break;
                default:
                    if (c > ' ' && c < 127 || c >= 0xA0) {
                        text[0] = c;
                        text[1] = 0;
                        type ();
                    }
            }
        }
        if (said) {
            last ();
        }
    }
}
