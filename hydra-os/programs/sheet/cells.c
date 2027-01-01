/*
** cells.c - sheet's cells, and working out what changed.
**   They're kept in the task's RAM banks, in pieces of whole 8s of bytes (sheet.h), each named by a ref.  The first bank
** has a ref for each 32 rows of each column (a K_INDEX, made when one of them is filled), and when each of those last
** changed, and the help's text; the second is where sums are worked out; the rest are the pieces'.  A piece given up is kept by its size, and
** taken again; when there's no room left, those side by side are joined.
**   A change has a number (gen).  Every formula is looked at once for each: the cells it needs first, then, if one of
** them changed at this change (or it's new itself), it's worked out, and has changed if it comes to something else.  The
** cells waiting for others are a list through the cells themselves (parent), so a chain of any length needs no stack.  A
** formula that needs one that's waiting for it goes round in a circle; so does what needs one that does.
*/

#include <string.h>
#include "sheet.h"

#pragma static-locals (on)

#define STAMPS      0x0D00      /* (bank.s's) */
#define UNITS       1024        /* A bank, in 8s */
#define LARGEST     84          /* The largest piece, in 8s (a formula of FHEAD + TEXT_MAX + CODE_MAX) */

#define S_WAITS     0x80        /* It's being looked at, or waiting for a cell it needs */
#define S_NEED      0x01        /* Something it needs has changed */
#define S_CIRCLE    0x02        /* It needs itself */

unsigned gen;
unsigned clen;
unsigned char sbank;
unsigned ncells;
unsigned char ncols;
unsigned nrows;

static unsigned char nb;                /* The banks used ... */
static unsigned top;                    /*   and what's used of the last, in 8s */
static unsigned char full;              /* <> 0: there are no more banks */
static unsigned char most;              /* None given up is larger than this */
static ref frees[LARGEST + 1];          /* The pieces given up, by size */
static ref forms;                       /* The formulas */
unsigned char tmp[256];

/* ---- Pieces */

static int newbank (void)
{
    int b;

    if (nb == 64 || full || (b = hy_banks_alloc (1)) < 0) {
        full = 1;
        return -1;
    }
    banks[nb] = b;
    ++nb;
    return b;
}

/* A piece of n 8s given up */
static void __fastcall__ give (ref r)
{
    register unsigned char* p = at (r);
    unsigned char n = p[1];

    p[0] = K_FREE;
    *(ref*) (p + 2) = frees[n];
    frees[n] = r;
    if (n > most) {
        most = n;
    }
}

/* n 8s from ref r on given up, in pieces */
static void giverun (ref r, unsigned n)
{
    unsigned char k;

    while (n) {
        k = n > LARGEST ? LARGEST : n;
        at (r)[1] = k;
        give (r);
        r += k;
        n -= k;
    }
}

/* Pieces given up that are side by side, joined */
static void join (void)
{
    unsigned char b;
    unsigned u, end, from;
    unsigned char* p;

    memset (frees, 0, sizeof frees);
    most = 0;
    for (b = 2; b < nb; ++b) {
        end = b == nb - 1 ? top : UNITS;
        from = 0xFFFF;
        for (u = 0; u < end; u += p[1]) {
            p = at ((unsigned) b << 10 | u);
            if (p[0] == K_FREE) {
                if (from == 0xFFFF) {
                    from = u;
                }
            } else if (from != 0xFFFF) {
                giverun ((unsigned) b << 10 | from, u - from);
                p = at ((unsigned) b << 10 | u);
                from = 0xFFFF;
            }
        }
        if (from != 0xFFFF) {
            giverun ((unsigned) b << 10 | from, u - from);
        }
    }
}

/* A piece for n bytes, its size written in it: its ref; 0: no room */
static ref __fastcall__ take (unsigned n)
{
    unsigned char k, size = (n + 7) >> 3, again = 0;
    ref r;
    register unsigned char* p;

    for (;;) {
        for (k = size; k <= most; ++k) {
            if ((r = frees[k]) != 0) {
                p = at (r);
                frees[k] = *(ref*) (p + 2);
                p[1] = size;
                if (k != size) {
                    giverun (r + size, k - size);
                }
                return r;
            }
        }
        if (size <= most) {
            most = size - 1;
        }
        if (UNITS - top < size) {
            if (newbank () < 0) {
                if (again) {
                    return 0;
                }
                again = 1;
                join ();
                continue;
            }
            if (top < UNITS) {
                giverun ((unsigned) (nb - 2) << 10 | top, UNITS - top);
            }
            top = 0;
        }
        r = (unsigned) (nb - 1) << 10 | top;
        top += size;
        at (r)[1] = size;
        return r;
    }
}

int cells_init (void)
{
    if (newbank () < 0 || newbank () < 0) {
        return -1;
    }
    sbank = banks[1];
    setbank (banks[0]);
    memset (HY_BANK_WINDOW, 0, 0x2000);
    memcpy (HY_BANK_WINDOW + HELP, &over, sizeof over);
    top = UNITS;
    return 0;
}

/* ---- A cell */

/* The 32 rows that lcol and row are in changed */
static void __fastcall__ stamp (unsigned row)
{
    setbank (banks[0]);
    *(unsigned*) (HY_BANK_WINDOW + STAMPS + ((unsigned) lcol << 6 | (row >> 4 & 0x3E))) = gen;
}

/* The cell at lcol and row given up, if there's one.  (Its place in the 32 rows is kept: its caller's) */
static void __fastcall__ drop (ref r)
{
    struct cell* c = (struct cell*) at (r);
    ref v = 0, next, k;

    if (c->kind == K_FORM) {
        if (c->vlen > 8) {
            v = *(ref*) c->val;
        }
        next = c->next;
        if (forms == r) {
            forms = next;
        } else {
            for (k = forms; (c = (struct cell*) at (k))->next != r; k = c->next) {
            }
            c->next = next;
        }
        if (v) {
            give (v);
        }
    }
    give (r);
}

static const unsigned char bits[8] = { 1, 2, 4, 8, 16, 32, 64, 128 };

int __fastcall__ put (unsigned row, const char* text)
{
    static unsigned char kind, skip, tlen, k;
    static ref r, old, b;
    static unsigned n;
    static struct cell* c;
    register unsigned char* p;
    unsigned char dir;
    unsigned char col = lcol;

    old = look (row);
    b = lblk;
    tlen = strlen (text);
    skip = clen = 0;
    kind = K_TEXT;
    n = HEAD + tlen;
    if (*text == '=') {
        compile (text + 1);
        lcol = col;                                         /* (It names other cells) */
        kind = K_FORM;
        n = FHEAD + tlen + clen;
    } else if (*text == '\'') {
        skip = 1;
    } else if ((*text >= '0' && *text <= '9') || *text == '-' || *text == '+' || *text == '.') {
        /* (Read into code; a number too long is text) */
        clen = plain (text);
        if (clen == 0) {
            clen = num_parse (code, NUM_ROOM, text, "d", 0);
        }
        if ((int) clen >= 0) {
            kind = K_NUM;
            n += clen;
        } else {
            clen = 0;
        }
    }

    if (tlen && b == 0) {                                   /* The first of its 32 rows */
        if ((b = take (70)) == 0) {
            return -1;
        }
        p = at (b);
        p[0] = K_INDEX;
        memset (p + 2, 0, 68);
        setbank (banks[0]);
        *(ref*) (HY_BANK_WINDOW + ((unsigned) lcol << 6 | (row >> 4 & 0x3E))) = b;
    }
    r = 0;
    if (tlen) {
        if ((r = take (n)) == 0) {
            return -1;
        }
        c = (struct cell*) at (r);
        c->kind = kind;
        c->col = lcol;
        c->row = row;
        c->chg = gen;
        c->tlen = tlen;
        c->vlen = kind == K_NUM ? clen : skip;
        if (kind == K_FORM) {
            c->next = forms;
            c->done = gen - 1;
            c->state = 0;
            c->vtype = V_NONE;
            c->clen = clen;
            forms = r;
        }
        p = (unsigned char*) c + (kind == K_FORM ? FHEAD : HEAD);
        memcpy (p, text, tlen);
        if (clen) {
            memcpy (p + tlen, code, clen);
        }
        ++ncells;
        if (lcol >= ncols) {
            ncols = lcol + 1;
        }
        if (row >= nrows) {
            nrows = row + 1;
        }
    }
    if (old) {
        drop (old);
        --ncells;
    }
    if (b) {
        p = at (b);
        k = row & 31;
        dir = bits[k & 7];
        *(ref*) (p + 6 + ((unsigned) k << 1)) = r;
        k >>= 3;
        if (kind == K_FORM && tlen) {
            p[2 + k] |= dir;
        } else {
            p[2 + k] &= ~dir;
        }
    }
    stamp (row);
    return 0;
}

/* ---- Working out */

static ref cur;                         /* The formula looked at */
static unsigned char need;              /* Its S_* */

/* st's value to cur, if it's another than it has: it has changed then */
static void keep (void)
{
    register struct cell* c;
    static unsigned char t, n;
    static unsigned row;
    static ref v;

    setbank (sbank);
    t = st[0];
    n = st[1];
    memcpy (tmp, st + 2, n);
    value (cur);
    if (vt == t && vl == n && memcmp (vp, tmp, n) == 0) {
        return;
    }
    if (vl > 8) {                                           /* (Its old place given up) */
        c = (struct cell*) at (cur);
        v = *(ref*) c->val;
        c->vlen = 0;
        give (v);
    }
    if (n > 8) {
        if ((v = take (n + 2)) == 0) {                      /* (No room: it says so) */
            t = V_ERR;
            n = 1;
            tmp[0] = E_BIG;
        } else {
            c = (struct cell*) at (v);
            c->kind = K_VALUE;
            memcpy (&c->col, tmp, n);
        }
    }
    c = (struct cell*) at (cur);
    if (n > 8) {
        *(ref*) c->val = v;
    } else {
        memcpy (c->val, tmp, n);
    }
    c->vtype = t;
    c->vlen = n;
    c->chg = gen;
    lcol = c->col;
    row = c->row;
    stamp (row);
}

/* A cell that cur needs, r: 0, seen to; 1, it's a formula that's to be worked out first */
static unsigned char __fastcall__ needs (ref r)
{
    register struct cell* c = (struct cell*) at (r);

    if (c->kind == K_FORM) {
        if (c->state & S_WAITS) {
            need |= S_CIRCLE;
            return 0;
        }
        if (c->done != gen) {
            return 1;
        }
        if (c->vtype == V_ERR && c->val[0] == E_CIRCLE) {
            need |= S_CIRCLE;
        }
    }
    if (c->chg == gen) {
        need |= S_NEED;
    }
    return 0;
}

/* Formula f, and the formulas it needs, first */
static void __fastcall__ visit (ref f)
{
    static ref par, r;
    static unsigned pos, br, end;
    static unsigned char bc;
    register struct cell* c;
    register unsigned char* p;

    cur = f;
    par = 0;
enter:
    c = (struct cell*) at (cur);
    c->parent = par;
    c->state = S_WAITS;                                     /* (It may name itself) */
    need = c->chg == gen ? S_NEED : 0;
    pos = 0;
    br = 0xFFFF;
load:
    c = (struct cell*) at (cur);
    clen = c->clen;
    memcpy (code, (unsigned char*) c + FHEAD + c->tlen, clen);
    while (pos < clen) {
        p = code + pos;
        switch (*p) {
            case C_NUM:
            case C_STR:
                pos += p[1] + 2;
                break;
            case C_CELL:
                lcol = p[1];
                r = look (*(unsigned*) (p + 2));
                if (r == 0) {
                    if (lchg == gen) {
                        need |= S_NEED;
                    }
                } else if (needs (r)) {
                    goto first;
                }
                pos += 4;
                break;
            case C_BLOCK:
                if (br == 0xFFFF) {
                    bc = p[1];
                    br = *(unsigned*) (p + 2);
                }
                end = *(unsigned*) (p + 5);
                for (;;) {
                    if (br > end) {
                        if (bc == p[4]) {
                            break;
                        }
                        ++bc;
                        br = *(unsigned*) (p + 2);
                    }
                    lcol = bc;
                    r = look (br);
                    if (lchg == gen) {
                        need |= S_NEED;
                    }
                    if (lblk == 0 || *(unsigned long*) (at (lblk) + 2) == 0) {
                        br = (br | 31) + 1;                 /* (No formula in the 32 rows) */
                        continue;
                    }
                    if (r && needs (r)) {
                        goto first;
                    }
                    ++br;
                }
                br = 0xFFFF;
                pos += 7;
                break;
            case C_CALL:
            case C_ERR:
                pos += p[0] == C_CALL ? 3 : 2;
                break;
            default:
                ++pos;
        }
    }
    if (need & S_CIRCLE) {
        setbank (sbank);
        st = HY_BANK_WINDOW;
        st[0] = V_ERR;
        st[1] = 1;
        st[2] = E_CIRCLE;
        keep ();
    } else if (need) {
        busy ();
        eval ();
        keep ();
    }
    c = (struct cell*) at (cur);
    c->done = gen;
    c->state = 0;
    par = c->parent;
    if (par == 0) {
        return;
    }
    cur = par;                                              /* Back to the one that waited for it, at the same cell */
    c = (struct cell*) at (cur);
    need = c->state & ~S_WAITS;
    pos = c->pos;
    bc = c->bc;
    br = c->br;
    goto load;

first:                                                      /* cur waits for r */
    c = (struct cell*) at (cur);
    c->state = need | S_WAITS;
    c->pos = pos;
    c->bc = bc;
    c->br = br;
    par = cur;
    cur = r;
    goto enter;
}

void work (void)
{
    static ref f, next;
    register struct cell* c;

    for (f = forms; f; f = next) {
        c = (struct cell*) at (f);
        next = c->next;
        if (c->done != gen) {
            visit (f);
        }
    }
}
