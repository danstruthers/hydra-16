/*
** show.c - a cell as it's shown: text as it is; a number in decimals, its column's (decimals), or as many as it takes, to
** 12 digits; what's wrong by its name.  A number's digits are made exactly (or, a third's, cut short after more than are
** wanted), and rounded as text.
*/

#include <string.h>
#include "sheet.h"

#pragma static-locals (on)

#define X           (HY_BANK_WINDOW + 0x0100)               /* The value */
#define WHOLE       ((char*) HY_BANK_WINDOW + 0x0200)       /* A number's digits, all of them */
#define OUT         ((char*) HY_BANK_WINDOW + 0x1100)       /*   and as they're shown */
#define ROOM        0x0E00
#define DIGITS      12
#define PLACES      60                                      /* (A small number's first digit is looked for this far) */

unsigned char decimals[COLS];

static unsigned char buf[256];
static const char* const wrong[] = { "#div0", "#circle", "#name", "#text", "#big", "#num", "#formula" };

unsigned dot;                           /* (WHOLE's) */
static unsigned len;                    /* OUT's length */

/* OUT = WHOLE with d decimals, rounded (a half away from 0); cut <> 0: without 0s at its end */
static void __fastcall__ rounded (unsigned char d, unsigned char cut)
{
    static unsigned n, first;
    static unsigned char up;
    register char* p = OUT;

    n = strlen (WHOLE);
    memcpy (p, WHOLE, n + 1);
    first = *p == '-';
    if (n == dot) {
        p[n++] = '.';
    }
    len = dot + 1 + d;
    up = n > len && p[len] >= '5';
    while (n < len) {
        p[n++] = '0';
    }
    if (up) {
        for (n = len; n-- > first; ) {
            if (p[n] != '.') {
                if (p[n] != '9') {
                    ++p[n];
                    break;
                }
                p[n] = '0';
            }
        }
        if ((int) n < (int) first) {                        /* (99.9: a digit more) */
            memmove (p + first + 1, p + first, len - first);
            p[first] = '1';
            ++len;
        }
    }
    if (cut) {
        while (p[len - 1] == '0' && d) {
            --len;
            --d;
        }
    }
    if (d == 0) {
        --len;
    }
    p[len] = 0;
    if (first && strspn (p + 1, "0.") == len - 1) {         /* (-0.00: 0.00) */
        memmove (p, p + 1, len);
        --len;
    }
}

/* WHOLE = the number X, cut short after n decimals if it's a rational */
static void __fastcall__ digits (unsigned char n)
{
    static num_t* x;
    char* p;

    if ((len = quick (WHOLE)) != 0) {
        return;
    }
    x = X;
    if (*X == NT_RATIONAL) {
        x = OUT;                                            /* (Up to PLACES: it has room) */
        num_to_fixed (x, ROOM, X, n);
    }
    len = num_display (WHOLE, ROOM, x, "d");
    p = strchr (WHOLE, '.');
    dot = p ? p - WHOLE : len;
}

char* __fastcall__ show (unsigned row, unsigned char width)
{
    static unsigned char d, n, k, kind;
    static ref r;
    register char* p;

    if ((r = look (row)) == 0) {
        return "";
    }
    d = decimals[lcol];
    value (r);
    if (vt == V_ERR) {
        return (char*) wrong[*vp - 1];
    }
    memcpy (buf, vp, vl);
    setbank (sbank);
    if (vt == V_TEXT) {
        memcpy (OUT, buf, vl);
        OUT[vl] = 0;
        return OUT;
    }
    memcpy (X, buf, vl);
    vp = X;
    kind = *X < NT_FIXED ? NK_INT : *X < NT_RATIONAL ? NK_FIXED : *X == NT_RATIONAL ? NK_RATIONAL : NK_COMPLEX;
    if (kind == NK_COMPLEX || (kind == NK_INT && d == FREE)) {
        if ((len = quick (OUT)) == 0) {
            len = num_display (OUT, ROOM, X, "d");
        }
        dot = len;
        goto fits;
    }
    if (d != FREE) {
        digits (d + 1);
        rounded (d, 0);
    } else {
        k = DIGITS + 1;
        for (;;) {
            digits (k);
            /* How many decimals make 12 digits: fewer by those before the point, more by the 0s after it */
            p = WHOLE;
            n = 0;
            if (*p == '-') {
                ++p;
                n = 1;
            }
            if (*p != '0') {
                d = dot - n > DIGITS ? 0 : DIGITS - (dot - n);
                break;
            }
            d = DIGITS;
            p = WHOLE + dot;
            if (*p) {
                ++p;
            }
            for (; *p == '0'; ++p) {
                ++d;
            }
            if (*p == 0) {
                d = k;                                      /* (All 0s, so far) */
            }
            if (kind != NK_RATIONAL || k > d || k >= PLACES) {
                break;
            }
            k = d + DIGITS + 1 > PLACES ? PLACES : d + DIGITS + 1;
        }
        if (d > PLACES) {
            d = PLACES;
        }
        rounded (d, 1);
    }
fits:
    if (width && len > width) {
        if (kind != NK_COMPLEX && dot <= width) {           /* (Fewer decimals, or none) */
            rounded (width > dot ? width - dot - 1 : 0, decimals[lcol] == FREE);
        }
        if (len > width) {
            memset (OUT, '#', width);
            OUT[width] = 0;
        }
    }
    return OUT;
}
