/*
** wfetch.c - (dq0w) an ally's errands and the character's gifts (slice 4.8, 2026-10-30: DENIZENS.md's fetching and
** influence; HOUSE.md's fetching and gifts), the world's part of them (the thing the UI names found, IO_FETCH, is
** things.c's part things's): what a denizen's mind says its body does with things (I_ROB's a: FE_TAKE, the thing fetched taken up where it lies,
** if it's still there, within its reach, light enough and its hands free; FE_GIVE, handed to the character, into its
** hand or pack, else set down at its feet; FE_GIFT, the character's thing given it, taken, a count of a lot split
** off), each told the UI (E_TASK TE_FETCHED).  What an actor carries for the character is its own while it does (the
** item store's IW_DEN, filed at its lair's home as its things are).
**
** All of it swapped part errands's (../dq0/swap.inc: dq0w.cfg's SW_errands), called through its stubs (bank.s's).
*/

#include <stddef.h>
#include <string.h>
#include <hydra.h>
#include "../dq0/hub.h"
#include "hub0.h"
#include "world.h"
#include "things.h"
#include "wbody.h"
#include "outfit.h"
#include "acts.h"

#pragma local-strings (on)
#pragma code-name ("SW_errands_CODE")
#pragma rodata-name ("SW_errands_RODATA")

unsigned __fastcall__ weight_of (unsigned i);   /* (Part things's) */
unsigned char __fastcall__ take_rule (unsigned n);  /* (Part take_rule's, wtake.c: the take rule, tk_x, tk_y) */
unsigned char __fastcall__ takes (unsigned n, const struct actor* a);   /* (Part take_rule's: the receiver's take rule) */
extern unsigned tk_x, tk_y;
unsigned char __fastcall__ carry (unsigned n, unsigned char hand_first);   /* (Part things's) */
unsigned char __fastcall__ den_got (unsigned i, unsigned char tell);   /* (Part den_acts's: wthings.c, a thing taken by body
                                                **   bd, its time and its carry, the character's rules) */
void light_now (void);                          /* (Part serve's) */
unsigned char __fastcall__ on_pc (unsigned i);  /* (Part things's) */
void __fastcall__ mix_join (unsigned i, unsigned n);   /* (Part mints's: two piles of coins' mints) */

#define FETCH_HANDS     200                     /* (Quarter pounds: the most a folk denizen fetches in its hands, 50 lb;
                                                **   one without hands, in its mouth, 3 lb: HOUSE.md's fetching) */
#define FETCH_MOUTH     12

#pragma bss-name (push, "SW_errands_RODATA")
static struct item rec;                         /* (A lot's part split off, a gift's count: part errands's image's, no part
                                                **   called as it's used; the main RAM's room) */
#pragma bss-name (pop)

/* Told (E_TASK TE_FETCHED: b the actor plus 1, how times 16; the thing's kind w1's high byte), by the world's one
** sender (dq0w.c's event: its copy here gone, 2026-11-11) */
#define told(how, kind) (evb = E_TASK_FETCHED_B (bk + 1, (how)), event (E_TASK, 0, E_TASK_FETCHED_W1 (kind)), ++HUB->den_seq)

void den_equip (void);                          /* (Part den_things's, wlimbs.c's: body bd's things told the referee) */
extern unsigned char den_eq_all;                /* (wlimbs.c's: told though nothing's left) */

/* A count k of lot n split off (a gift's, a trade's: its own record, the rest left where it was): the part's number,
** or 0 (the store full) */
static unsigned __fastcall__ lot (unsigned n, unsigned k)
{
    unsigned c;

    for (c = 1; c < ilim && item_at (c)->kind; ++c) {
    }
    if (c >= ilim) {
        return 0;
    }
    memcpy (&rec, item_at (n), sizeof rec);
    item_at (n)->qty -= k;
    rec.qty = k;
    rec.flags &= ~I_NAMED;
    rec.id = 0;                                 /* (Its own number as it's next looked at: make_own's; its coins' mints
                                                **   the lot's, in the same shares) */
    memcpy (item_at (c), &rec, sizeof rec);
    if (c >= ihigh) {
        ihigh = c + 1;
    }
    return c;
}

static void fit (void);

unsigned char __fastcall__ den_carry (unsigned n, unsigned char hand_first);   /* (Part den_acts's: every actor's carry, */
void __fastcall__ den_hold (unsigned n, const struct actor* a, unsigned char f);    /*   its own) */

/* Thing n given body bd, taken as it takes any thing up (the take rule's carry: a hand free first, else put away, coins
** in its purse, its take rule's room; kept, the market's, its own on it but not in a hand, as before); the referee told
** what it holds */
static void __fastcall__ taken (unsigned n, unsigned char kept)
{
    if (kept) {
        den_hold (n, &bd, 0);
    } else {
        den_carry (n, 1);
    }
    den_equip ();
}

/* The act table's give row's time (a thing handed over, every actor's: the one-path plan's stage 2, 2026-11-23) */
static unsigned give_t (void)
{
    struct actq q;

    act_get (q, AC_GIVE);
    return q.r.time;
}

/* Body bd's errand (its intent, I_ROB with a: FE_TAKE, FE_GIVE, FE_GIFT; t the thing, w1 w2 where it lay; a gift's,
** a trade's, w1 a count of a lot split off, FE_GIFT's w2 1 kept, not held: the market's coins and goods, 2026-11-02) */
void __fastcall__ s_den_fetch (const struct msg* q)
{
    struct item* p;
    unsigned n, c;
    unsigned char kind, how;

    if (!q) {
        fit ();                                 /* (The character's outfit's, s_outfit's: below) */
        return;
    }
    n = I_ROB_THING (*q);
    how = I_ROB_ERRAND (*q);
    p = item_at (n);
    kind = p->kind;
    if (how == FE_TAKE) {                       /* (Taken up where it lies: still there, within its reach, by the take
                                                **   rule) */
        c = take_rule (n);
        if (c == IR_NOT_HERE && (!kind || tk_x != I_ROB_X (*q) || tk_y != I_ROB_Y (*q) || item_at (n)->kind != kind)) {
            c = 0xFF;                           /* (Gone from where it lay) */
        }
        if (c == IR_OK) {
            den_got (n, 0);                     /* (Its time, the take row's and its reach; carried, a hand first, else
                                                **   its pack: the one-path plan's stage 2, things and robbery) */
            den_equip ();
        }
        hub_map (0);
        told (c == IR_OK ? FT_TOOK : c == 0xFF ? FT_GONE : c == IR_NOT_HERE ? FT_FAR : c == IR_FULL ? FT_HANDS :
            FT_HEAVY, kind);
        return;
    }
    if (how == FE_GIVE) {                       /* (Handed over, beside the character: its hand or its pack, else at
                                                **   its feet; its own, or in a thing it carries: a trade's, its coins
                                                **   in its pouch, a count of them split off) */
        if (!kind || t_holder (n) != bd.did ||  /* (Its own, however deep: tprim.c's) */
            (I_ROB_COUNT (*q) && I_ROB_COUNT (*q) < item_at (n)->qty && !(n = lot (n, I_ROB_COUNT (*q))))) {
            hub_map (0);
            return;
        }
        p = item_at (n);
        p->flags &= ~I_HELD;
        if ((unsigned) (bd.x - bpx + 1) > 2 || (unsigned) (bd.y - bpy + 1) > 2 || bd.sn != bps ||
            !carry (n, I_ROB_KEPT (*q) != 1)) {   /* (Kept: into its pack first, the market's) */
            t_down (n, bd.sn, bpx, bpy);        /* (At the character's feet: tprim.c's) */
            hub_map (0);
            den_eq_all = 1;
            den_equip ();                       /* (Out of its hands: the referee told, as for a throw) */
            told (FT_FEET, kind);
            return;
        }
        if (I_ROB_KEPT (*q) == 1 && kind == KI_PENNIES) {   /* (Coins kept: joined to a pile of the character's alike, the
                                                **   market's, 2026-11-02) */
            for (c = 0; (c = items (c, IN_ACTOR | IN_ITEM, 0)) != 0; ) {
                if (c != n && item_at (c)->kind == kind && !(item_at (c)->flags & I_NAMED) && on_pc (c) &&
                    (unsigned) item_at (c)->qty + item_at (n)->qty <= 250) {
                    mix_join (c, n);
                    item_at (c)->qty += item_at (n)->qty;
                    item_at (n)->kind = 0;
                    break;
                }
            }
        }
        equip_now ();                           /* (What's to hand now, and its load: the referee's) */
        light_now ();
        den_eq_all = 1;
        den_equip ();                           /* (And the giver's: out of its hands) */
        bd.ready += give_t ();                  /* (Handed over: the give row's, every actor's; a round before) */
        told (FT_GAVE, kind);
        return;
    }
    if (how == FE_GIFT) {                       /* (The character's thing, given: a count of a lot split off) */
        if (!kind) {
            hub_map (0);
            return;
        }
        c = n;
        if (I_ROB_COUNT (*q) && I_ROB_COUNT (*q) < p->qty && !(n = lot (n, I_ROB_COUNT (*q)))) {
            hub_map (0);
            return;
        }
        how = I_ROB_KEPT (*q);
        p = item_at (n);
        if (how == 2) {                         /* (Food: eaten as it's taken, one of a lot, the rest taken by the
                                                **   take rule; its meal's time, the denizens' own eating's, wtake.c's:
                                                **   the mind's fed, T3's used up, 2026-11-24) */
            if (p->qty > 1) {
                --p->qty;
            } else {
                p->kind = 0;
            }
        }
        if (!item_at (n)->kind) {
        } else if (how != 1 && (how = takes (n, &bd)) != IR_OK) {   /* (Into its hands or onto it by the receiver's
                                                **   take rule, every handing's (one-path.md's step 4, one8's): too heavy, its
                                                **   hands full and no room, the giver's still, its lot whole again) */
            if (c != n) {
                item_at (c)->qty += item_at (n)->qty;
                item_at (n)->kind = 0;
            }
            hub_map (0);
            if (I_ROB_KEPT (*q) != 2) {
                told (how == IR_FULL ? FT_HANDS : FT_HEAVY, kind);
                return;
            }
        } else {
            taken (n, how == 1);                /* (Kept: put away first, the market's, 2026-11-02) */
        }
        hub_map (0);
        equip_now ();
        light_now ();
        if (I_ROB_KEPT (*q) == 2) {
            bd.ready += 3000;
            told (FT_ATE, kind);
            return;
        }
        told (FT_GOT, kind);
    }
}

/* An outfit fits the character's strength (HOUSE.md's an outfit that fits; ost.kept what it bears, quarter pounds): the list's
** things left out, the heaviest first (a lot's one at a time: two spare torches), till it weighs that at most or nothing's left
** to leave: never what it wears for clothes and shoes, its pack, its belt and what hangs from it (a waterskin, full), a
** container with something in it, its light lit, its fire-maker, its food.  Not refunded: left at home */
#pragma bss-name (push, "SW_errands_RODATA")    /* (Its own data, wanted only while it runs: not the main RAM's) */
static void fit (void)
{
    static const unsigned char keep[] = { KI_CLOTHES, KI_SANDALS, KI_SHOES, KI_TINDERBOX, KI_RATIONS };
    register struct ofit* e;
    register const struct kind* k;
    static unsigned t, w, bd;
    static unsigned char n, j, i, best, more;

    hub_map (0);
    if (HUB->pc_lump & PL_NOFIT) {
        return;                                 /* (dq0 -F's, the tests': as it's drawn) */
    }
    hub_map (KIND_BANK);
    n = OF_N;
    for (;;) {
        best = 0xFF;
        bd = more = 0;
        for (j = 0, e = OF_LIST; j < n; ++j, ++e) {
            k = CATALOGUE + e->kind;
            if (k->craft == AP_WEAPON && (k->flags & K_HAND) && !(k->form & KF_TENS)) {
                ++more;                         /* (Its weapons: the last, the lightest, kept) */
            }
        }
        k = CATALOGUE + KI_PENNIES;             /* (Its money, to come, s_kit's: never left out) */
        t = LOT_WT (k->form, k->weight * (ost.budget >> 2));
        for (j = 0, e = OF_LIST; j < n; ++j, ++e) {
            k = CATALOGUE + e->kind;
            w = e->kind == KI_OIL ? 4 : k->weight;  /* (A flask of oil weighed full, its pint a pound: H16's) */
            i = e->qty;
            if (k->form & KF_TENS) {
                w = LOT_WT (k->form, w * i);
                i = 1;
            } else if ((k->flags & K_PLURAL) && !(k->form & KF_COUNT)) {
                i = 1;
            }
            t += w * i;
            if (k->craft == AP_WEAPON) {
                t += w >> 2;                    /* (At most: a strong character's heavy version, s_kit's) */
            }
            if (e->flags & TF_FULL) {
                t += 20;                        /* (A waterskin's four pints, five pounds) */
            }
            if (w <= bd || (e->flags & TF_LIT) || ((k->flags & (K_CONTAINER | K_BELT)) && (e->place == PL_WORN ||
                e->place == PL_BELT))) {
                continue;
            }
            for (i = 0; i < sizeof keep && keep[i] != e->kind; ++i) {
            }
            if (i < sizeof keep || (more == 1 && k->craft == AP_WEAPON && (k->flags & K_HAND) && !(k->form & KF_TENS))) {
                continue;
            }
            for (i = 0; i < n && OF_LIST[i].in != j + 1; ++i) {
            }
            if (i == n) {
                bd = w;
                best = j;
            }
        }
        if (t <= ost.kept || best == 0xFF) {
            break;
        }
        e = OF_LIST + best;
        k = CATALOGUE + e->kind;
        if (e->qty > 1 && !(k->form & KF_TENS) && (!(k->flags & K_PLURAL) || (k->form & KF_COUNT))) {
            --e->qty;
            continue;
        }
        --n;
        memcpy (e, e + 1, (n - best) * sizeof *e);   /* (Upward, a byte at a time: the list's own) */
        for (j = 0, e = OF_LIST; j < n; ++j, ++e) {
            if (e->in > best + 1) {
                --e->in;
            }
        }
    }
    OF_N = n;
    hub_map (0);
}
#pragma bss-name (pop)
