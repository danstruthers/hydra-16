/*
** things.c - (dq0p) the things the character perceives (DUNGEON.md: items; items.h): the item store's records read
** (the world's alone to write: games/dq0w/things.c), never written: the things the character sees lying about, named
** in what it perceives (sight.c's), and the lit things lying about (view.c's lamps).  The world makes the things a
** look saw their own after it (the senses' record's); a chunk the maker's stocked the world hasn't yet, the world's
** asked to put its things down before they're looked for (the hub's stock).  A kind's record copied out of the
** catalogue's bank (the world's, the hub's) as it's wanted.
*/

#include <string.h>
#include <hydra.h>
#include "../dq0/hub.h"
#include "../dq0w/world.h"
#include "view.h"
#include "light.h"
#include "things.h"

#define NK      NKINDS                          /* (The catalogue's, and the theme's after them: theme.h) */

unsigned char piece[256];                       /* (A look's rows (view.c): a buffer in main RAM) */

/* A thing's record, copied out */
static struct item rec;

/* (item_at and items are items.s's, in assembly: its store's layout the build's from these headers, dq0hub_items.inc) */

/* A kind's record, copied out of the catalogue's bank (into one of two, in turn): the catalogue's bank left in the
** window */
static const struct kind* __fastcall__ kind_of (unsigned char k)
{
    static struct kind kb[2];
    static unsigned char next;
    struct kind* r = &kb[next++ & 1];

    hub_map (KIND_BANK);
    memcpy (r, CATALOGUE + (k < NK ? k : 0), sizeof *r);
    return r;
}

/* Item i's record copied out (into q) */
static void __fastcall__ fetch (struct item* q, unsigned i)
{
    struct item* p = item_at (i);

    if (!p->kind) {                             /* (A free record: only its kind, none, the rest unread; a look
                                                **   about goes through every record, and most are free) */
        q->kind = 0;
        return;
    }
    memcpy (q, p, sizeof *q);
}

/* Where a thing lies about: on a square, or on a surface that is (a table's): the record on the square (its own, or
** the surface's, copied), or 0 */
static const struct item* __fastcall__ lying (const struct item* q)
{
    static struct item s;

    if (q->where == IW_SQUARE || q->where == IW_PORTAL) {
        return q;                               /* (A portal's part as a thing lying there) */
    }
    if (q->where != IW_ITEM) {
        return 0;
    }
    fetch (&s, q->x);
    return s.where == IW_SQUARE && (q->y >= IC_MARK ? IC_PREP (q->y) == CP_ON : kind_of (s.kind)->keeps & KF_ON) ? &s :
        0;                                      /* (On a chest's lid too: its compartment's prep, items.h's IC_MARK) */
}

/* Whether kind k has a compartment past its first that things lie on (a chest's lid's top: the catalogue's comps, at the
** start of its bank, the world's; COMMANDS-CRITIQUE.md's step 6b, 2026-11-15): the kinds that have, a bit each, made
** from the table the first time (a look's every container asked) */
static unsigned char lids[32], lids_ok;
static unsigned char __fastcall__ on_lid (unsigned char k)
{
    const struct comp* p;

    if (!lids_ok) {
        hub_map (CAT_BANK);
        for (p = (const struct comp*) 0x8000; p->kind; ++p) {
            if (p != (const struct comp*) 0x8000 && p[-1].kind == p->kind && p->prep == CP_ON) {
                lids[p->kind >> 3] |= 1 << (p->kind & 7);
            }
        }
        lids_ok = 1;
    }
    return lids[k >> 3] & 1 << (k & 7);
}

/* The records lying on squares near the character (stratum near_sn, 20 squares each way of near_x, near_y; a look one
** way's WAY_R, its reach, 2026-11-18), as the look's lamps found them (things_lamps's pass of the store), in order,
** for things_seen's (near_ok: the list whole, the store as it was: the world waits for the look, and writes the store
** meanwhile only as a chunk's stocked); and every record in a thing, with its thing (onv, onx: on_ok, the list whole),
** for the things seen on a surface or a lid (farlook's, 2026-12-17: the pass one, items.s's lit_next, the store gone
** through once a look, not once for the lamps, again for those seen, and again for each surface seen: some 150,000
** cycles of a look one way's at Eyesight 18; more in things than NON, on_near's list of those in a thing lying near,
** the store gone through once more, on_try).  NNEAR and NON items.s's too */
#define NNEAR           48
#define NON             64
unsigned nearv[NNEAR], near_x, near_y, onv[NON], onx[NON];
unsigned char nnear, near_ok, near_sn, near_r, near_w, non, on_ok, on_try;  /* (near_r, near_w: things_seen's reach, a look
                                                **   one way's further, its whole width) */
unsigned __fastcall__ lit_next (unsigned i);    /* (items.s's: the next lit record after i, those near and those in a
                                                **   thing listed on the way; 0, none) */

/* The chunks the maker's stocked that the world hasn't put the things of down yet (their slots CS_FRESH): the world
** asked to, and waited for (it's waiting for the look meanwhile) */
void things_stocked (void)
{
    unsigned char k;
    struct cslot* c;

    hub_map (WORLD_BANK);
    for (k = NCSLOTS, c = WREC->cslot; k && c->used != CS_FRESH; --k, ++c) {
    }
    hub_map (0);
    if (k) {
        hub_call (&HUB->stock, T_WORLD);
        HUB->stock.state = REQ_FREE;
        near_ok = on_ok = 0;                    /* (Things put down: the store gone through again) */
    }
}

/* ---- The things the character sees (sight.c's): on the squares it sees now, not hidden, named, where they lie; a
** surface's things after it, seen with it (hid 2: on the one before), and how far off each is made out (hid's high
** four bits: the kind's, squares past a speck, for the UI's words at a distance).  Each entry made in se (struct
** sight's item's layout: its way and square the square's), then copied in */
static struct { char name[14]; unsigned char qty, plural, rel, hid; unsigned n, x, y; } se;
typedef char se_fits[sizeof se == sizeof ((struct sight*) 0)->item[0] ? 1 : -1];

static void __fastcall__ seen_one (struct sight* s, unsigned i, unsigned char on)
{
    const struct kind* k;

    fetch (&rec, i);
    k = kind_of (rec.kind);
    strcpy (se.name, k->name);
    se.plural = (k->flags & K_PLURAL) != 0;
    se.qty = rec.qty;
    on = on ? 2 : (rec.flags & I_HIDDEN) != 0;
    se.hid = (rec.flags & I_LIT ? on | 4 : on) | k->seen << 4;
    se.n = i;
    memcpy (&s->item[s->nitems++], &se, sizeof se);
}

/* The records in a thing lying near (in nearv), in the store's order, in onv (their things in onx): on_ok, the list
** whole (the store's more in things than the pass's list held; farlook's, 2026-12-17: once a look, not once for each
** surface seen; the paged ROM's, the senses' module's) */
#pragma code-name (push, "ROMCODE")
static void on_near (void)
{
    static unsigned j, c;
    static unsigned char m;

    on_try = 0;
    non = 0;
    for (j = 0; (j = items (j, IN_ITEM, 0)) != 0; ) {
        c = ip->x;
        for (m = 0; m < nnear && nearv[m] != c; ++m) {
        }
        if (m < nnear) {
            if (non == NON) {
                return;
            }
            onv[non] = j;
            onx[non++] = c;
        }
    }
    on_ok = 1;
}
#pragma code-name (pop)

void __fastcall__ things_seen (struct sight* s, unsigned char sn, unsigned x, unsigned y, unsigned char face)
{
    static struct item q;
    static unsigned char k, listed, onl, on, pit, m;
    static const struct kind* kq;
    static struct item* r;
    static unsigned qx, qy;
    unsigned i = 0, j;
    unsigned char* p;

    s->nitems = 0;
    onl = near_sn == sn && near_x == x && near_y == y;
    listed = near_ok && onl;                    /* (The look's list of those near, or the store gone through; and its
                                                **   list of those in a thing, or the store gone through for each) */
    k = 0;
    while (s->nitems < SEE_ITEMS && (i = listed ? (k < nnear ? nearv[k++] : 0) : items (i, IN_SQUARE, 0)) != 0) {
        r = item_at (i);                        /* (Looked at in place, copied out only if it's seen) */
        if (r->sn != sn || (r->flags & (I_HIDDEN | I_KNOWN)) == I_HIDDEN || r->x - x + near_r > near_w ||
            r->y - y + near_r > near_w) {
            continue;
        }
        qx = r->x;
        qy = r->y;
        if (!(p = at (sn, qx, qy)) || !(*p & T_VIS)) {
            continue;
        }
        pit = TILE (*p) == T_PIT && (qx != x || qy != y);   /* (Down in a pit, not at its feet: hid 8, "In the pit
                                                **   ...", the user's, 2026-11-18, H10) */
        fetch (&q, i);
        se.rel = q.x == x && q.y == y ? 0xFF : REL8 (bearing ((int) (q.x - x), (int) (q.y - y)), face);
        se.x = q.x;
        se.y = q.y;
        seen_one (s, i, 0);
        if (pit) {
            s->item[s->nitems - 1].hid |= 8;
        }
        kq = kind_of (q.kind);
        on = kq->keeps & KF_ON;
        if (on || ((kq->flags & K_CONTAINER) && on_lid (q.kind))) {  /* (What's on a surface, on a chest's lid, seen
                                                **   with it: its compartment's, not a desk's drawer's, 2026-11-16; the
                                                **   pass's list of those in a thing, if it's whole, in the store's order) */
            if (listed && !on_ok && on_try) {
                on_near ();             /* (More in things than the pass's list held:
                                                **   those in a thing lying near, the store gone through once) */
            }
            if (onl && on_ok) {
                for (m = 0; s->nitems < SEE_ITEMS && m < non; ++m) {
                    if (onx[m] == i && (j = onv[m], item_at (j)->y >= IC_MARK ? IC_PREP (item_at (j)->y) == CP_ON : on)) {
                        seen_one (s, j, 1);
                    }
                }
            } else {
                for (j = 0; s->nitems < SEE_ITEMS && (j = items (j, IN_X | IN_ITEM, i)) != 0; ) {
                    if (item_at (j)->y >= IC_MARK ? IC_PREP (item_at (j)->y) == CP_ON : on) {
                        seen_one (s, j, 1);
                    }
                }
            }
        }
    }
}

/* The lit things lying about (on squares within LAMP_FAR of (x, y), on surfaces there; but in a sconce: its room's
** own light), the light layer's lamps (light.c's: their squares, their reach); and those within LAMP_R, view.c's (the
** chunks round them reached); and in the same pass of the store, the records lying on squares near it, for
** things_seen (nearv) */
#define LAMP_R          28
#pragma static-locals (push, on)                /* (The main RAM's since farlook's, 2026-12-17: part way_near's before,
                                                **   copied in for it each look; a whole look one way copies none) */
void give_way (void);                           /* (dq0p.c's: the look giving way to the UI's command in hand) */

/* A lamp of reach r on square lx, ly: the light layer's, and view.c's if it's near the character */
static void __fastcall__ lamp_put (unsigned lx, unsigned ly, unsigned char r)
{
    struct lamp* l;

    light_lamp (lx, ly, r);
    if (nlamps < NLAMPS && lx - near_x + LAMP_R <= 2 * LAMP_R && ly - near_y + LAMP_R <= 2 * LAMP_R) {
        l = &lamp[nlamps++];
        l->x = lx;
        l->y = ly;
        l->r = r;
    }
}

/* Daylight falling in (2026-11-03: HOUSE.md's what shows the sky, for review): the world's emitters of it, near the
** character (the hub's tb.skx, sky: the skylights, the windows on the surface with shutters open, the shafts open to the
** sky), each a lamp, the light layer's, for every actor alike, of the world's reach now (tb.sun, by the true clock):
** by day 4, at dawn and dusk 2, by night none */
static void sky_lamps (void)
{
    unsigned char n, r;

    hub_map (0);
    r = HUB->tb.sun;
    for (n = r ? HUB->tb.nsky : 0; n--; ) {
        lamp_put (HUB->tb.skx[n], HUB->tb.sky_[n], r);
    }
}
#pragma static-locals (pop)

void __fastcall__ things_lamps (unsigned char sn, unsigned x, unsigned y)
{
    const struct item* s;
    const struct actor* a;
    unsigned i = 0;
    unsigned char r;

    give_way ();
    nlamps = 0;
    light_lamps_begin ();
    nnear = non = 0;
    near_ok = on_ok = on_try = 1;                        /* (The list of those near: a look one way's as far as it looks, the
                                                **   store not gone through again for it, 2026-11-18; too many for the
                                                **   list, gone through; and those in a thing, farlook's) */
    near_r = v_way ? WAY_R : 20;
    near_w = 2 * near_r;
    near_sn = sn;
    near_x = x;
    near_y = y;
    sky_lamps ();
    while ((i = lit_next (i)) != 0) {         /* (Each lit one on a square, in a thing, a portal's part: those near
                                                **   and those in a thing listed on the way, things_seen's) */
        fetch (&rec, i);
        if (!(s = lying (&rec)) || s->sn != sn || s->x - x + LAMP_FAR > 2 * LAMP_FAR ||
            s->y - y + LAMP_FAR > 2 * LAMP_FAR || s->kind == KI_SCONCE) {
            continue;                           /* (A sconce's torch lit: its room's own light, R_LIT, the world's) */
        }
        lamp_put (s->x, s->y, kind_of (rec.kind)->light);
    }
    for (i = 0; i < NACTORS; ++i) {             /* (Each actor's light it carries lit: a lamp at its square, as the
                                                **   character's is its own, the world's alight: the one-path plan's
                                                **   lights, 2026-11-23) */
        hub_map (0);
        a = &HUB->actor[i];
        if ((r = DLIGHT[i] & AL_REACH) != 0 && (a->state & 1) && a->sn == sn && a->x - x + LAMP_FAR <= 2 * LAMP_FAR &&
            a->y - y + LAMP_FAR <= 2 * LAMP_FAR) {
            lamp_put (a->x, a->y, r);
        }
    }
    light_lamps_end (sn);
}
