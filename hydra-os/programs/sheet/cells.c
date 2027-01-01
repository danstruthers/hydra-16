/*
** cells.c - sheet's cells, and working out what changed.
**   They're kept in the task's RAM banks, in pieces of whole 8s of bytes (sheet.h), each named by a ref.  The first bank
** has a ref for each 32 rows of each column (a K_INDEX, made when one of them is filled), and when each of those last
** changed; the second is where sums are worked out; the rest are the pieces'.  A piece given up is kept by its size, and
** taken again; when there's no room left, those side by side are joined.  A formula given up stays in their list till the
** next sweep of it, so that changing a thousand doesn't look for each.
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
unsigned char code[CODE_MAX];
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
ref forms;                              /* The formulas */
static unsigned char dead;              /* <> 0: some of them are given up, and still in the list */
static int spare = -1;                  /* A bank kept for putting a change back */
unsigned char urgent;
unsigned char worth;
unsigned char tmp[256];

/* ---- Pieces */

static int newbank (void)
{
    int b;

    if (nb == 64 || full || (b = hy_banks_alloc (1)) < 0) {
        full = 1;
        if (!urgent || spare < 0) {
            return -1;
        }
        b = spare;
        spare = -1;
    }
    banks[nb] = b;
    ++nb;
    return b;
}

void keepspare (void)
{
    spare = hy_banks_alloc (1);
}

/* A piece given up */
void __fastcall__ give (ref r)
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

/* The formulas that are given up out of their list */
void sweep (void)
{
    static ref last, r, next, v;
    register struct cell* c;

    dead = 0;
    last = 0;
    for (r = forms; r; r = next) {
        c = (struct cell*) at (r);
        next = c->next;
        if (c->kind != K_DEAD) {
            last = r;
            continue;
        }
        v = c->vlen > 8 ? *(ref*) c->val : 0;
        if (last) {
            ((struct cell*) at (last))->next = next;
        } else {
            forms = next;
        }
        give (r);
        if (v) {
            give (v);
        }
    }
}

/* A piece for n bytes, its size written in it: its ref; 0: no room */
ref __fastcall__ take (unsigned n)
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
                if (dead) {
                    sweep ();
                }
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
    top = UNITS;
    return 0;
}

/* The sheet emptied, and its banks given back but the first two */
void cells_clear (void)
{
    while (nb > 2) {
        hy_banks_free (banks[--nb], 1);
    }
    memset (frees, 0, sizeof frees);
    most = full = dead = 0;
    forms = 0;
    ncols = 0;
    ncells = nrows = 0;
    top = UNITS;
    setbank (banks[0]);
    memset (HY_BANK_WINDOW, 0, 0x2000);
    if (spare < 0) {
        keepspare ();
    }
}

/* ---- A cell */

/* The 32 rows that lcol and row are in changed */
static void __fastcall__ stamp (unsigned row)
{
    setbank (banks[0]);
    *(unsigned*) (HY_BANK_WINDOW + STAMPS + ((unsigned) lcol << 6 | (row >> 4 & 0x3E))) = gen;
}

static const unsigned char bits[8] = { 1, 2, 4, 8, 16, 32, 64, 128 };

/* The index of the 32 rows that lcol and row are in, made if there's none; 0: no room for it */
ref __fastcall__ block (unsigned row)
{
    register unsigned char* p;
    static ref b;

    look (row);
    if ((b = lblk) == 0 && (b = take (70)) != 0) {
        p = at (b);
        p[0] = K_INDEX;
        memset (p + 2, 0, 68);
        setbank (banks[0]);
        *(ref*) (HY_BANK_WINDOW + ((unsigned) lcol << 6 | (row >> 4 & 0x3E))) = b;
    }
    return b;
}

/* row's place in index b (lcol's): cell r (0: none), a formula or not; and it's changed */
static void __fastcall__ enter (ref b, unsigned row, ref r, unsigned char form)
{
    register unsigned char* p = at (b);
    unsigned char k = row & 31;
    unsigned char bit = bits[k & 7];

    *(ref*) (p + 6 + ((unsigned) k << 1)) = r;
    k >>= 3;
    if (form) {
        p[2 + k] |= bit;
    } else {
        p[2 + k] &= ~bit;
    }
    stamp (row);
    if (r) {
        if (lcol >= ncols) {
            ncols = lcol + 1;
        }
        if (row >= nrows) {
            nrows = row + 1;
        }
    }
}

void __fastcall__ move (unsigned row, unsigned char col, unsigned to)
{
    static ref r;
    static unsigned char form;
    register struct cell* c;

    if ((r = look (row)) == 0) {
        return;
    }
    enter (lblk, row, 0, 0);
    c = (struct cell*) at (r);
    c->col = col;
    c->row = to;
    form = c->kind == K_FORM;
    lcol = col;
    enter (block (to), to, r, form);
}

int __fastcall__ put (unsigned row, const char* text)
{
    static unsigned char kind, skip, tlen;
    static ref r, old, b;
    static unsigned n;
    static struct cell* c;
    static struct cell was;
    register unsigned char* p;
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

    if (tlen && b == 0 && (b = block (row)) == 0) {         /* (The first of its 32 rows) */
        return -1;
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
    }
    if (old) {
        c = (struct cell*) at (old);
        if (c->kind == K_FORM) {
            c->kind = K_DEAD;                               /* (Given up by the next sweep) */
            dead = 1;
            if (worth) {
                memcpy (&was, c, sizeof was);
                c->vlen = 0;                                /* (A long value's piece goes with it) */
                c = (struct cell*) at (r);
                c->chg = was.chg;
                c->vtype = was.vtype;
                c->vlen = was.vlen;
                memcpy (c->val, was.val, sizeof was.val);
            }
        } else {
            give (old);
        }
        --ncells;
    }
    if (b) {
        enter (b, row, r, r && kind == K_FORM);
    }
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

    if (dead) {
        sweep ();
    }
    for (f = forms; f; f = next) {
        c = (struct cell*) at (f);
        next = c->next;
        if (c->done != gen) {
            visit (f);
        }
    }
}
