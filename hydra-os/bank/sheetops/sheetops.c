/*
** sheetops.c - what changes a sheet on the screen, and puts it back: a cell filled in, a block copied, filled or emptied,
** rows and columns put in and taken out, a column's width and decimals; undo and redo.
** A bank program of sheet's (../../programs/sheet/sheet.h: its memory, and the b_ functions).
**   What there was before each change is kept in the sheet's own banks, in pieces: a list, the newest first, each change's
** after a J_MARK.  To undo one, they're put back in that order, and what they replace is kept in a second list in the same
** way; so redo is undo, from that one.  A change that runs out of room is put back at once.
**   When rows or columns are put in or taken out, each formula that names a cell after them is changed to name the same one
** where it is now (a cell that's gone: #ref).  The cells themselves are moved by their places in the index.
*/

#include <stdlib.h>
#include <string.h>
#include "../../programs/sheet/sheet.h"

#pragma static-locals (on)

/* A piece of the lists: K_UNDO, its size in 8s, the one before it, J_*, a column, a row, a byte, and that many of text */
#define J_MARK      0           /* A change starts: the chosen cell, and ver as it was (the text, 2) */
#define J_PUT       1           /* A cell had this text */
#define J_WIDTH     2           /* A column had this width ... */
#define J_PLACES    3           /*   these decimals */
#define J_SHIFT     4           /* Lines were put in, or (5) taken out: 0 rows or 1 columns; from where; how many */
#define J_HEAD      9

static ref top[2];              /* The lists: to undo, to redo */
static ref mark;                /* This change's J_MARK */
static unsigned char side;      /* The list that's kept in */
static unsigned char must;      /* <> 0: a change that can't be kept isn't made */
static unsigned char lost;      /* <> 0: this one isn't kept */
static unsigned vers;           /* The newest version */

/* What adj does to a formula's cells */
static unsigned char how;       /* M_* */
#define M_COPY      0           /* They move as the formula does, by dc and dr (but for a $) */
#define M_IN        1           /* num lines were put in at from: columns, or rows ... */
#define M_OUT       2           /*   or taken out */
static int dc, dr;
static unsigned char axis;      /* 0: rows, 1: columns */
static int from, num, limit;
static unsigned char cut;       /* <> 0: a block went past the edge, and ends at it */
static unsigned char any;       /* <> 0: there's something to move */

/* ---- What there was */

static void __fastcall__ drop (ref r)
{
    ref next;

    for (; r; r = next) {
        b_fetch (tmp, r, 4);
        next = *(ref*) (tmp + 2);
        b_give (r);
    }
}

/* Room made: what was undone is given up, then older changes, then (if that's allowed: must) what's kept of this one.  0:
** there's none to make */
static unsigned char yield (void)
{
    static ref k;

    if (must && top[1]) {
        drop (top[1]);
        top[1] = 0;
        return 1;
    }
    if (mark) {
        b_fetch (tmp, mark, 4);
        if ((k = *(ref*) (tmp + 2)) != 0) {
            *(ref*) (tmp + 2) = 0;
            b_store (mark, tmp, 4);
            drop (k);
            return 1;
        }
        if (must) {
            return 0;
        }
        mark = 0;
        lost = 1;
    }
    k = top[side];
    top[side] = 0;
    drop (k);
    return k != 0;
}

/* One more kept: text s, n bytes.  0: there's no room, and it has to be */
static unsigned char __fastcall__ keep (unsigned char what, unsigned char c, unsigned r, const char* s, unsigned char n)
{
    static ref k;
    register unsigned char* p = tmp;

    for (;;) {
        if (lost) {
            return 1;
        }
        if ((k = b_take (J_HEAD + n)) != 0) {
            break;
        }
        if (!yield ()) {
            lost = !must;
            return lost;
        }
    }
    b_fetch (p, k, 2);                                      /* (Its size) */
    p[0] = K_UNDO;
    *(ref*) (p + 2) = top[side];
    p[4] = what;
    p[5] = c;
    *(unsigned*) (p + 6) = r;
    p[8] = n;
    memcpy (p + J_HEAD, s, n);
    b_store (k, p, J_HEAD + n);
    top[side] = k;
    return 1;
}

/* A column's setting kept, if it isn't the usual one */
static unsigned char __fastcall__ keepset (unsigned char c)
{
    return (widths[c] == WIDTH || keep (J_WIDTH, c, widths[c], "", 0)) &&
        (decimals[c] == FREE || keep (J_PLACES, c, decimals[c], "", 0));
}

/* ---- Changes, each kept */

/* text put in a cell that has has */
static unsigned char __fastcall__ set (unsigned char c, unsigned r)
{
    busy ();
    if (!keep (J_PUT, c, r, has, strlen (has))) {
        return 0;
    }
    if (r < first) {
        first = r;
    }
    if (r > final) {
        final = r;
    }
    lcol = c;
    while (b_put (r, text) < 0) {
        if (!yield ()) {
            if (!urgent) {
                return 0;
            }
            b_put (r, text + strlen (text));                /* (Its place, then, for what was there) */
            return b_put (r, text) == 0;
        }
    }
    return 1;
}

static unsigned char __fastcall__ fill (unsigned char c, unsigned r)
{
    b_typed (c, r);
    return strcmp (has, text) == 0 || set (c, r);
}

static unsigned char __fastcall__ empty (unsigned char c, unsigned r1, unsigned char c2, unsigned r2)
{
    unsigned r;

    text[0] = 0;
    for (; c <= c2; ++c) {
        for (r = r1; r <= r2; ++r) {
            lcol = c;
            if (b_look (r) == 0) {
                if (lblk == 0) {
                    r |= 31;
                }
            } else if (!fill (c, r)) {
                return 0;
            }
        }
    }
    return 1;
}

/* ---- A formula's cells */

static int cn[2], rn[2];                /* One cell, or a block's two */
static unsigned char fixed[2];          /* Its $s: 1 before the column, 2 before the row */

/* The cell at s, the kth: what's after it; 0: there isn't one */
static const char* __fastcall__ cell (register const char* s, unsigned char k)
{
    const char* e;
    unsigned char f;

    if ((e = cellname (s)) == 0) {
        return 0;
    }
    cn[k] = lcol;
    rn[k] = lrow;
    f = *s == '$';
    while (++s != e) {
        if (*s == '$') {
            f |= 2;
        }
    }
    fixed[k] = f;
    return e;
}

/* Column or row v[0] to v[1] after the lines were put in or taken out.  0: there's nothing left of it */
static unsigned char __fastcall__ shifted (register int* v)
{
    unsigned char b = v[0] > v[1];
    int lo = v[b];
    int hi = v[b ^ 1];

    if (how == M_IN) {
        if (lo >= from) {
            lo += num;
        }
        if (hi >= from && (hi += num) >= limit) {
            hi = limit - 1;
            cut = 1;
        }
    } else {
        if (lo >= from + num) {
            lo -= num;
        } else if (lo >= from) {
            lo = from;
        }
        if (hi >= from + num) {
            hi -= num;
        } else if (hi >= from) {
            hi = from - 1;
        }
    }
    v[b] = lo;
    v[b ^ 1] = hi;
    return lo <= hi;
}

static unsigned char same;    /* adj's: <> 0: the formula has no blocks and no #ref: it comes to what it did */

/* text = the formula has as how says (anything else: as it is).  0: it'd be too long; 1: it's the same; 2: it isn't, or
** the way back wouldn't give it.  (It's made in code, which has room: a cell's name is twice as long at most) */
#define made        ((char*) code)
static unsigned char adj (void)
{
    static const char* s;
    static const char* e;
    static const char* q;
    static unsigned char two, k, good, other;
    static int c, r;
    register char* d = made;

    other = same = 1;
    s = has;
    if (*s != '=') {
        strcpy (text, s);
        return 1;
    }
    while (*s) {
        if ((*s == '$' || (*s | 0x20) >= 'a' && (*s | 0x20) <= 'z') && (e = cell (s, 0)) != 0) {
            two = 0;
            q = e;
            while (*q == ' ') {
                ++q;
            }
            if (*q == ':') {
                while (*++q == ' ') {
                }
                if ((q = cell (q, 1)) != 0) {
                    two = 1;
                    same = 0;
                    e = q;
                }
            }
            if (!two) {
                cn[1] = cn[0];
                rn[1] = rn[0];
            }
            c = cn[0] + cn[1];
            r = rn[0] + rn[1];
            if (how == M_COPY) {
                good = 1;
                for (k = 0; k <= two; ++k) {
                    if (!(fixed[k] & 1)) {
                        cn[k] += dc;
                    }
                    if (!(fixed[k] & 2)) {
                        rn[k] += dr;
                    }
                    if (cn[k] < 0 || cn[k] >= COLS || rn[k] < 0 || rn[k] >= ROWS) {
                        good = 0;
                    }
                }
                if (!two) {
                    cn[1] = cn[0];
                    rn[1] = rn[0];
                }
            } else {
                cut = 0;
                good = shifted (axis ? cn : rn);
                other |= cut << 1;
            }
            if (!good) {
                strcpy (d, "#ref");
                d += 4;
                other = 2;
                same = 0;
            } else if (cn[0] + cn[1] == c && rn[0] + rn[1] == r) {      /* (As it was: as it was typed) */
                k = e - s;
                memcpy (d, s, k);
                d += k;
            } else {
                other = 2;
                for (k = 0; k <= two; ++k) {
                    if (k) {
                        *d++ = ':';
                    }
                    if (fixed[k] & 1) {
                        *d++ = '$';
                    }
                    letters (d, cn[k]);
                    d += strlen (d);
                    if (fixed[k] & 2) {
                        *d++ = '$';
                    }
                    utoa (rn[k] + 1, d, 10);
                    d += strlen (d);
                }
            }
            s = e;
        } else if (*s == '"') {                             /* Text */
            do {
                *d++ = *s++;
            } while (*s && *s != '"');
            if (*s) {
                *d++ = *s++;
            }
        } else {                                            /* A word, a number, or one character */
            do {
                k = *s;
                *d++ = *s++;
            } while ((k >= '0' && k <= '9' || (k | 0x20) >= 'a' && (k | 0x20) <= 'z' || k == '_' || k == '.' || k == '#') &&
                (*s >= '0' && *s <= '9' || (*s | 0x20) >= 'a' && (*s | 0x20) <= 'z' || *s == '_' || *s == '.'));
        }
        if ((unsigned) (d - made) > TEXT_MAX) {
            return 0;
        }
    }
    *d = 0;
    strcpy (text, made);
    return other & 2 ? 2 : 1;
}

/* ---- Rows and columns */

/* Each cell from line from on moved by num; or (see <> 0) only seen that its new place has an index: 0: no room */
static unsigned char __fastcall__ cells (unsigned char see)
{
    static unsigned char c, c1, c2, out;
    static unsigned r, r1, r2;

    out = how == M_OUT;
    c1 = axis ? from + (out ? num : 0) : 0;
    r1 = axis ? 0 : from + (out ? num : 0);
    if (c1 >= ncols || r1 >= nrows) {
        return 1;
    }
    c2 = ncols - 1;
    r2 = nrows - 1;
    dc = axis ? out ? -num : num : 0;
    dr = axis ? 0 : out ? -num : num;
    c = out ? c1 : c2;
    for (;;) {
        r = out ? r1 : r2;
        for (;;) {
            lcol = c;
            if (b_look (r) == 0) {
                if (lblk == 0) {                            /* (None in the 32 rows) */
                    r = out ? r | 31 : r & ~31;
                }
            } else if (see) {
                any = 1;
                lcol = c + dc;
                while (b_block (r + dr) == 0) {
                    if (!yield ()) {
                        return 0;
                    }
                }
            } else {
                b_move (r, c + dc, r + dr);
            }
            if (out) {
                if (r >= r2) {
                    break;
                }
                ++r;
            } else {
                if (r <= r1) {
                    break;
                }
                --r;
            }
        }
        if (c == (out ? c2 : c1)) {
            return 1;
        }
        c += out ? 1 : -1;
    }
}

/* how lines (M_IN, M_OUT) at from, num of them: rows, or columns: R_* */
static unsigned char shift (void)
{
    static ref f, next;
    static unsigned char c, k;
    static unsigned r, old;
    register unsigned char* p;

    limit = axis ? COLS : ROWS;
    if (how == M_OUT && !(axis ? empty (from, 0, from + num - 1, ROWS - 1) : empty (0, from, COLS - 1, from + num - 1))) {
        return R_ROOM;
    }
    any = 0;
    k = how == M_IN ? limit - num : from;                   /* (The columns whose settings go) */
    if (axis) {
        for (c = from; c < COLS; ++c) {
            any |= widths[c] != WIDTH || decimals[c] != FREE;
        }
        for (c = k; c < k + num; ++c) {
            if (!keepset (c)) {
                return R_ROOM;
            }
        }
    }
    b_sweep ();
    for (f = forms; f; f = next) {
        b_fetch (tmp, f, FHEAD + 24);                       /* (Most are short) */
        next = ((struct cell*) tmp)->next;
        k = ((struct cell*) tmp)->tlen;
        if (k > 24) {
            b_fetch (tmp, f, FHEAD + TEXT_MAX);
        }
        c = ((struct cell*) tmp)->col;
        r = ((struct cell*) tmp)->row;
        p = tmp;
        memcpy (has, p + FHEAD, k);
        has[k] = 0;
        if ((k = adj ()) == 0) {
            return R_LONG;
        }
        if (k == 2) {
            worth = same;
            k = set (c, r);
            worth = 0;
            if (!k) {
                return R_ROOM;
            }
        }
    }
    if (!cells (1)) {
        return R_ROOM;
    }
    if (!any && top[side] == mark) {                        /* (Only empty cells: it's no change) */
        return R_OK;
    }
    if (!keep (J_SHIFT + (how == M_OUT), axis, from, "", num)) {
        return R_ROOM;
    }
    cells (0);
    old = axis ? ncols : nrows;
    if (how == M_OUT && old > from) {
        old = old > from + num ? old - num : from;
        if (axis) {
            ncols = old;
        } else {
            nrows = old;
        }
    }
    if (axis) {
        k = COLS - from - num;
        for (p = widths; ; p = decimals) {
            if (how == M_IN) {
                memmove (p + from + num, p + from, k);
                memset (p + from, p == widths ? WIDTH : FREE, num);
            } else {
                memmove (p + from, p + from + num, k);
                memset (p + from + k, p == widths ? WIDTH : FREE, num);
            }
            if (p == decimals) {
                break;
            }
        }
    }
    first = 0;
    final = ROWS;
    relaid = 1;
    return R_OK;
}

/* ---- */

/* A change starts, kept in list k.  0: no room for it */
static unsigned char __fastcall__ begin (unsigned char k)
{
    ++gen;
    told = hy_ticks () | 1;
    first = ROWS;
    final = relaid = lost = 0;
    goc = cc;
    gor = cr;
    side = k;
    mark = 0;
    if (!keep (J_MARK, cc, cr, (char*) &ver, 2)) {
        return 0;
    }
    mark = top[k];
    return 1;
}

/* The newest change of list k put back.  0: some of it couldn't be */
static unsigned char __fastcall__ back (unsigned char k)
{
    static unsigned char what, c, n, good;
    static unsigned w;
    static ref r;
    register unsigned char* p;

    good = 1;
    do {
        r = top[k];
        p = tmp;
        b_fetch (p, r, J_HEAD + TEXT_MAX);
        top[k] = *(ref*) (p + 2);
        what = p[4];
        c = p[5];
        w = *(unsigned*) (p + 6);
        n = p[8];
        p += J_HEAD;
        switch (what) {
            case J_PUT:
                memcpy (text, p, n);
                text[n] = 0;
                b_give (r);
                good &= fill (c, w);
                break;
            case J_WIDTH:
                b_give (r);
                good &= keep (J_WIDTH, c, widths[c], "", 0);
                widths[c] = w;
                relaid = 1;
                break;
            case J_PLACES:
                b_give (r);
                good &= keep (J_PLACES, c, decimals[c], "", 0);
                decimals[c] = w;
                relaid = 1;
                break;
            case J_MARK:
                goc = c;
                gor = w;
                ver = *(unsigned*) p;
                b_give (r);
                break;
            default:
                b_give (r);
                how = what == J_SHIFT ? M_OUT : M_IN;
                axis = c;
                from = w;
                num = n;
                good &= shift () == R_OK;
        }
    } while (what != J_MARK);
    return good;
}

/* Undo (k 0), or redo (1) */
static unsigned char __fastcall__ undo (unsigned char k)
{
    unsigned char good;

    if (top[k] == 0) {
        return R_NONE;
    }
    must = 0;
    urgent = 1;
    begin (k ^ 1);
    good = back (k);
    urgent = 0;
    if (!lost) {                                            /* (Its own place to go to, for the way back) */
        b_fetch (tmp, mark, J_HEAD);
        tmp[5] = goc;
        *(unsigned*) (tmp + 6) = gor;
        b_store (mark, tmp, J_HEAD);
    }
    return good ? R_OK : R_LOST;
}

/* Cell c, r copied, its formula's cells moved by dc and dr */
static unsigned char __fastcall__ copy (unsigned char c, unsigned r)
{
    b_typed (c, r);
    return adj () == 0 ? R_LONG : fill (c + dc, r + dr) ? R_OK : R_ROOM;
}

/* The block copied: to the chosen cell (A_COPY), or its first row or column to the rest */
static unsigned char __fastcall__ copies (unsigned char what)
{
    static unsigned char k, c, w;
    static unsigned r, h;

    how = M_COPY;
    w = bc2 - bc1;
    h = br2 - br1;
    if (what == A_COPY) {
        if (cc + w >= COLS || cr + h >= ROWS) {
            return R_EDGE;
        }
        dc = cc - bc1;
        dr = cr - br1;
        for (r = 0; r <= h; ++r) {                          /* (From the end that isn't written over first) */
            for (c = 0; c <= w; ++c) {
                if ((k = copy (dc > 0 ? bc2 - c : bc1 + c, dr > 0 ? br2 - r : br1 + r)) != 0) {
                    return k;
                }
            }
        }
        return R_OK;
    }
    for (r = br1; r <= br2; ++r) {
        for (c = bc1; c <= bc2; ++c) {
            dc = what == A_RIGHT ? c - bc1 : 0;
            dr = what == A_RIGHT ? 0 : r - br1;
            if ((dc || dr) && (k = copy (c - dc, r - dr)) != 0) {
                return k;
            }
        }
    }
    return R_OK;
}

/* Lines what (A_INSROW ...), amount of them, at the chosen cell */
static unsigned char __fastcall__ lines (unsigned char what)
{
    unsigned char c, c1;
    unsigned r, r1;

    axis = (what - A_INSROW) & 1;
    how = what >= A_DELROW ? M_OUT : M_IN;
    from = axis ? cc : cr;
    limit = axis ? COLS : ROWS;
    num = amount > limit - from ? limit - from : amount;
    if (how == M_IN) {                                      /* The last ones have to be empty */
        c1 = axis ? COLS - num : 0;
        r1 = axis ? 0 : ROWS - num;
        for (c = c1; c < ncols; ++c) {
            for (r = r1; r < nrows; ++r) {
                lcol = c;
                if (b_look (r)) {
                    return R_EDGE;
                }
                if (lblk == 0) {
                    r |= 31;
                }
            }
        }
    }
    return shift ();
}

/* ---- */

/* What the chosen cell came to, if its formula is wrong: R_* */
static unsigned char wrong (void)
{
    ref f;
    register struct cell* c = (struct cell*) tmp;

    lcol = cc;
    if ((f = b_look (cr)) != 0) {
        b_fetch (tmp, f, FHEAD);
        if (c->kind == K_FORM && c->vtype == V_ERR) {
            if (c->val[0] == E_NAME) {
                return R_NAME;
            }
            if (c->val[0] == E_FORMULA) {
                return R_READ;
            }
        }
    }
    return R_OK;
}

unsigned char __fastcall__ change (unsigned char what)
{
    static unsigned char r;

    if (what == A_UNDO || what == A_REDO) {
        if ((r = undo (what - A_UNDO)) != R_NONE) {
            b_work ();
        }
        return r;
    }
    must = what != A_EMPTY && (what != A_PUT || text[0]);   /* (So a full sheet can be emptied) */
    if (!begin (0)) {
        return R_ROOM;
    }
    switch (what) {
        case A_PUT:
            r = fill (cc, cr) ? R_OK : R_ROOM;
            break;
        case A_EMPTY:
            r = empty (bc1, br1, bc2, br2) ? R_OK : R_ROOM;
            break;
        case A_COPY:
        case A_DOWN:
        case A_RIGHT:
            r = copies (what);
            break;
        case A_WIDTH:
        case A_PLACES:
            r = R_OK;
            if (what == A_WIDTH ? amount == widths[cc] : amount == decimals[cc]) {
                break;
            }
            if (what == A_WIDTH ? !keep (J_WIDTH, cc, widths[cc], "", 0) : !keep (J_PLACES, cc, decimals[cc], "", 0)) {
                r = R_ROOM;
                break;
            }
            if (what == A_WIDTH) {
                widths[cc] = amount;
            } else {
                decimals[cc] = amount;
            }
            relaid = 1;
            break;
        default:
            r = lines (what);
    }
    if (r) {                                                /* Put back */
        lost = urgent = 1;
        if (!back (0)) {
            r = R_LOST;
        }
        urgent = 0;
    } else if (!lost && top[0] == mark) {                   /* (Nothing's changed) */
        top[0] = 0;
        b_fetch (tmp, mark, 4);
        top[0] = *(ref*) (tmp + 2);
        b_give (mark);
        return what == A_PUT ? wrong () : R_OK;
    } else {
        drop (top[1]);
        top[1] = 0;
        ver = ++vers;
    }
    b_work ();
    return r == R_OK && what == A_PUT ? wrong () : r;
}
