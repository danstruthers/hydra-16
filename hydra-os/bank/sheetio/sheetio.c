/*
** sheetio.c - the sheet written to its file, and the help's text.  A bank program of sheet's (../../programs/sheet/sheet.h:
** its memory, and the b_ functions).
*/

#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include "../../programs/sheet/sheet.h"

#pragma static-locals (on)

/* The sheet written to its file, by way of a new one */
static unsigned char save (void)
{
    static char new[HY_PATH_MAX + 6];
    static unsigned char c, n;
    static unsigned r;
    static int fd;
    char* p;

    strcpy (new, path);
    p = strrchr (new, '/');
    p = p ? p + 1 : new;
    if (strlen (p) > 27) {
        p[27] = 0;
    }
    strcat (new, ".new");
    if ((fd = open (new, O_WRONLY | O_CREAT | O_TRUNC)) < 0) {
        goto wrong;
    }
    flush ();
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
    " ^O: save as   ^X: end\n"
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
    if (what == A_HELP) {
        o_str (help);
        return R_OK;
    }
    return save ();
}
