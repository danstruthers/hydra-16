/*
** wfetch.c - (dq0w) an ally's errands and the character's gifts (slice 4.8, 2026-10-30: DENIZENS.md's fetching and
** influence; HOUSE.md's fetching and gifts), the world's part of them (the thing the UI names found, IO_FETCH, is
** things.c's part things's): what a denizen's mind says its body does with things (its intents, each its own kind since one20's: I_FETCH, the thing fetched taken up where it lies,
** if it's still there, within its reach, light enough and its hands free; I_GIVE, handed to the character, into its
** hand or pack, else refused, the giver's still (one9's: set down at its feet before); I_RECEIVE, the character's thing given it, taken, a count of a lot split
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
extern unsigned tk_x, tk_y;
unsigned char __fastcall__ den_got (unsigned i, unsigned char tell);   /* (Part den_acts's: wthings.c, a thing taken by body
                                                **   bd, its time and its carry, the character's rules) */
void light_now (void);                          /* (Part serve's) */
unsigned char __fastcall__ on_pc (unsigned i);  /* (Part things's) */
void __fastcall__ mix_join (unsigned i, unsigned n);   /* (Part mints's: two piles of coins' mints) */

#define FETCH_HANDS     200                     /* (Quarter pounds: the most a folk denizen fetches in its hands, 50 lb;
                                                **   one without hands, in its mouth, 3 lb: HOUSE.md's fetching) */
#define FETCH_MOUTH     12

/* Told (E_TASK TE_FETCHED: b the actor plus 1, how times 16; the thing's kind w1's high byte), by the world's one
** sender (dq0w.c's event: its copy here gone, 2026-11-11) */
#define told(how, kind) (evb = E_TASK_FETCHED_B (bk + 1, (how)), event (E_TASK, 0, E_TASK_FETCHED_W1 (kind)), ++HUB->den_seq)

void den_equip (void);                          /* (Part den_things's, wlimbs.c's: body bd's things told the referee) */
extern unsigned char den_eq_all;                /* (wlimbs.c's: told though nothing's left) */

#pragma bss-name (push, "SW_errands_RODATA")
static struct item rec;                         /* (A lot's part split off, a gift's count: part errands's image's, no part
                                                **   called as it's used; the main RAM's room) */
#pragma bss-name (pop)

/* A count k of lot n split off (a gift's, a trade's: its own record, the rest left where it was): the part's number,
** or 0 (the store full) */
static unsigned __fastcall__ elot (unsigned n, unsigned k)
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

void __fastcall__ den_hold (unsigned n, const struct actor* a, unsigned char f);   /* (Part den_acts's) */
static void fit (void);
void __fastcall__ den_gift (const struct msg* q);   /* (Part den_gift's, below) */

/* Body bd's errand (its intent: I_FETCH, I_GIVE, I_RECEIVE; t the thing, w1 w2 where it lay; a gift's,
** a trade's, w1 a count of a lot split off, I_RECEIVE's w2 1 kept, not held: the market's coins and goods, 2026-11-02) */
void __fastcall__ s_den_fetch (const struct msg* q)
{
    struct item* p;
    unsigned n, c;
    unsigned char kind, how;

    if (!q) {
        fit ();                                 /* (The character's outfit's, s_outfit's: below) */
        return;
    }
    n = I_ITEM_THING (*q);
    how = q->kind;
    p = item_at (n);
    kind = p->kind;
    if (how == I_FETCH) {                       /* (Taken up where it lies: still there, within its reach, by the take
                                                **   rule) */
        c = take_rule (n);
        if (c == IR_NOT_HERE && (!kind || tk_x != I_FETCH_X (*q) || tk_y != I_FETCH_Y (*q) || item_at (n)->kind != kind)) {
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
    if (how == I_GIVE && (I_GIVE_TO (*q) || !q->who)) {
        den_gift (q);                           /* (A gift to an actor, or the character's: part den_gift's, below) */
        return;
    }
    if (how == I_GIVE) {                       /* (Handed over, beside the character: part handle's, the receiver's
                                                **   take rule, every handing's (its hand or its pack; kept, the market's,
                                                **   its pack first), the give row; its own, or in a thing it carries: a
                                                **   trade's, its coins in its pouch, a count of them split off) */
        c = n;
        if (!kind || t_holder (n) != bd.did ||  /* (Its own, however deep: tprim.c's) */
            (I_GIVE_COUNT (*q) && I_GIVE_COUNT (*q) < item_at (n)->qty && !(n = elot (n, I_GIVE_COUNT (*q))))) {
            hub_map (0);
            return;
        }
        hwho = bk + 1;
        hc = I_GIVE_KEPT (*q) == 1 ? HC_KEPT : 0;
        if ((unsigned) (bd.x - bpx + 1) > 2 || (unsigned) (bd.y - bpy + 1) > 2 || bd.sn != bps ||
            (how = handle (HV_HAND, n)) != IR_OK) {   /* (Not beside it, or no hand and no room: refused alike, every
                                                **   handing's, the giver's still, its lot whole again: set down at the
                                                **   character's feet before, one9's) */
            if (c != n) {
                item_at (c)->qty += item_at (n)->qty;
                item_at (n)->kind = 0;
            }
            hub_map (0);
            told (how == IR_FULL ? FT_FULL : FT_FAR, kind);
            return;
        }
        if (I_GIVE_KEPT (*q) == 1 && kind == KI_PENNIES) {   /* (Coins kept: joined to a pile of the character's alike, the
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
        told (FT_GAVE, kind);
        return;
    }
    if (how == I_RECEIVE) {                       /* (The payer's coins, or the goods sold, taken and kept (the market's,
                                                **   2026-11-02: its own on it), a count of a lot split off; a gift the
                                                **   giver's own deed since one17c's, gift's above) */
        if (!kind || (I_RECEIVE_COUNT (*q) && I_RECEIVE_COUNT (*q) < p->qty && !(n = elot (n, I_RECEIVE_COUNT (*q))))) {
            hub_map (0);
            return;
        }
        den_hold (n, &bd, 0);
        den_equip ();                           /* (What it holds told the referee) */
        hub_map (0);
        equip_now ();
        light_now ();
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

/* ==== Part den_gift (one17c's: part errands's room): a thing handed over, every giver's, and the market's goods and coins
** taken (I_GIVE, I_RECEIVE: s_den_fetch's) */
#pragma code-name (push, "SW_den_gift_CODE")
#pragma rodata-name (push, "SW_den_gift_RODATA")
#pragma bss-name (push, "SW_den_gift_RODATA")
static struct item grec;                         /* (A lot's part split off, a gift's count: part den_gift's image's, no part
                                                **   called as it's used; the main RAM's room) */
#pragma bss-name (pop)

/* (Part den_gift's own copy, its grec its own:) a count k of lot n split off (a gift's, a trade's: its own record, the rest left where it was): the part's number,
** or 0 (the store full) */
static unsigned __fastcall__ lot (unsigned n, unsigned k)
{
    unsigned c;

    for (c = 1; c < ilim && item_at (c)->kind; ++c) {
    }
    if (c >= ilim) {
        return 0;
    }
    memcpy (&grec, item_at (n), sizeof grec);
    item_at (n)->qty -= k;
    grec.qty = k;
    grec.flags &= ~I_NAMED;
    grec.id = 0;                                 /* (Its own number as it's next looked at: make_own's; its coins' mints
                                                **   the lot's, in the same shares) */
    memcpy (item_at (c), &grec, sizeof grec);
    if (c >= ihigh) {
        ihigh = c + 1;
    }
    return c;
}

/* A gift (I_GIVE: its thing t, a count w1 of a lot (0 all), w2 1 kept, the market's) by giver me (q->who: 0 the
** character, its intent the UI's, "give the dagger to the bandit"; else body bd) to receiver to (b: 0 the character, else
** an actor plus 1), every giver's (one17c's, the one-path rewrite's step 9: the minds' sway before, SW_GIVE and s_gift,
** the character's alone).  The giver's own, however deep (tprim.c's); the receiver beside it, else refused, no time.  A
** receiver whose mind the world reads (an actor's: its welcome the hub's gwel, its mind's): mindless, it pays
** no heed; senseless, it can't take it; a beast, it has no use for what isn't food: refused, no time.  Else the giver's
** test (the book's Rhetoric, P_PERSUADE; to a beast Animalcraft, P_ANIMALS: HOUSE.md's gifts), in the world's slot, at the
** receiver's steps: its attitude to the giver (to the character, the hub's; to any other giver, indifferent: it keeps
** no attitude to another actor), its kind's sway, the gift's worth to one of its means (kinds.txt's standing: under a
** quarter of them -1, a quarter 0 ... four times 4), food the more welcome (2; the hungry 2 more, the very hungry 4).
** Badly, an insult: spurned, not taken.  Else handed by the receiver's take rule (part handle's: an actor's hands or its
** pack; refused alike, the giver's still, its lot whole again), food eaten as it's taken (one of a lot; its meal's time
** the receiver's, the denizens' own eating's).  The give row's time the giver's, the offer made; taken or spurned, the
** receiver's mind told (E_FIGHT FO_GIFT: its grade, the gift's band, food eaten; the minds' to move its attitude, its
** regard, its hunger).  Told: the character's gift (E_TASK TE_GIFT, GF_*; the receiver's taking, TE_FETCHED); an actor's
** seen (E_BEAT WB_HANDS_TO).  A gift to the character (an ally's fetching, a trade's goods) asks nothing: no mind of the
** world's to sway (s_den_fetch's handing) */
static const unsigned means[5] = { 4, 16, 48, 192, 960 };   /* (Farthings: a penny, 4d, 12d, 48d, 240d) */
unsigned char __fastcall__ mix_worth (unsigned i);   /* (Part mints's: a pile's worth, hundredths) */
void __fastcall__ den_seen (unsigned w, unsigned o);   /* (Part den_acts's) */
/* Receiver to's meal of the gift's food, by the ruleset (one19's: B9, every eater's want the referee's, wfeed.c's way):
** RS_TIME, no minutes, a meal of a ration begun, other the eater; the reply the actors' want, put where the minds read
** it, the eater's meals left where the world reads them (dmeal) */
static void __fastcall__ gift_fed (unsigned char to)
{
    struct req* r;
    unsigned char e, lv;

    hub_map (0);
    r = &HUB->slot[SLOT_WORLD];
    r->kind = RS_TIME;
    r->actor = 0;
    r->other = to;
    r->a = r->b = 0;
    RS_TIME_MINUTES (*r) = RS_TIME_BLEEDERS (*r) = 0;
    RS_TIME_DROWNED (*r) = 0;
    RS_TIME_MEAL (*r) = 1 | 0x80;
    RS_TIME_DRINK (*r) = 0;
    WANT_LIVE (r, lv);
    r = hub_ask (SLOT_WORLD);
    r->state = REQ_FREE;
    e = RS_TIME_LEFT (*r);
    WANT_PUT (r, lv);
    hub_map (UI_BANK);
    UIREC->dmeal[(to - 1) & 7] = e;
}

#define gift_told(how, kind)    (evb = E_TASK_GIFT_B (to, (how)), event (E_TASK, 0, E_TASK_GIFT_W1 (kind)))
void __fastcall__ s_den_gift (const struct msg* q)
{
    struct msg m;                               /* (On the C stack: the main RAM's room) */
    struct actq aq;
    struct req* r;
    const struct kind* kp;
    unsigned n = I_GIVE_THING (*q), c = n, w, v, ct = I_GIVE_COUNT (*q);
    unsigned char me = q->who, to = I_GIVE_TO (*q), k = (to - 1) & 7, kind, food, el, how = 0xFF, t, mat, cs, bst;
    signed char g, gr = 0;

    if (!me) {
        BD_GET (k);                             /* (The character's: body bd its receiver) */
    }
    act_get (aq, AC_GIVE);                      /* (The give row's time, every giver's) */
    hub_map (0);
    t = me ? HUB->actor[k].sn : bps;            /* (The other's square: the receiver's, an actor giver's; else the
                                                **   character's) */
    w = me ? HUB->actor[k].x : bpx;
    v = me ? HUB->actor[k].y : bpy;
    el = HUB->gwel[k];
    bst = (el & GW_MEANS) == GW_BEAST;
    if (!to || (me && !HUB->actor[k].state) || (!me && !bd.state) || (kind = item_at (n)->kind) == 0 ||
        (me ? t_holder (n) != bd.did : !on_pc (n))) {
        goto none;                              /* (Not its own, or none to give it to: refused, no time) */
    }
    mat = item_at (n)->mat;
    cs = item_at (n)->qty;
    if (!ct || ct > cs) {
        ct = cs;
    }
    if (t != bd.sn || (unsigned) (w - bd.x + 1) > 2 || (unsigned) (v - bd.y + 1) > 2) {
        how = GF_FAR;                           /* (Not beside it) */
        goto none;
    }
    hub_map (KIND_BANK);
    kp = CATALOGUE + kind;
    food = !strcmp (kp->tool, "food");
    v = kp->value;
    if (kp->mat == MT_SILVER && mat != MT_SILVER) {   /* (Worth by material, HOUSE.md's, as the appraisal's: things.c's) */
        v = mat == MT_GOLD ? v * 20 : mat == MT_STONE ? v * 8 : mat == MT_GLASS ? v / 10 : v / 60;
    }
    if ((kp->form & (KF_SMALL | KF_COUNT)) == (KF_SMALL | KF_COUNT)) {
        v = (unsigned) ((unsigned long) v * mix_worth (n) / 100);   /* (A pile of coins: as a local would take it) */
    }
    hub_map (0);
    w = v && ct > 0xFFFFU / v ? 0xFFFFU : v * ct;
    if ((el & GW_SWAY) == GW_MINDLESS) {
        how = GF_NOHEED;
    } else if ((me ? HUB->actor[k].doing : bd.doing) == DO_DOWN) {
        how = GF_DOWN;
    } else if (bst && !food) {
        how = GF_NOUSE;
    }
    if (how != 0xFF) {
        goto none;                              /* (Refused, no time) */
    }
    if (!me) {
        gift_told (GF_OFFER, kind);             /* ("You offer the bandit the dagger.": its own deed, told first) */
    }
    v = means[bst ? 0 : (el & GW_MEANS) >> 3];
    for (g = -1, w = w < 0x4000 ? w << 2 : 0xFFFF; g < 4 && w >= v; ++g, v <<= 1) {
    }                                           /* (Under a quarter of its means a paltry gift, -1; a quarter 0, a half
                                                **   1, its means 2, twice 3, four times 4) */
    if (food) {
        g += 2 + (el & GW_VERY ? 4 : el & GW_HUNGRY ? 2 : 0);
    }
    r = &HUB->slot[SLOT_WORLD];
    r->text[0] = 0;                             /* (No tongue wanted: a gift speaks for itself) */
    r->kind = RS_TEST;
    r->actor = me;
    RS_TEST_PURPOSE (*r) = bst ? P_ANIMALS : P_PERSUADE;
    RS_TEST_HOW (*r) = 0;
    RS_TEST_STEPS (*r) = (signed char) (me ? AT_INDIFFERENT : bd.attitude) - 3 + (el & GW_SWAY) - 4 + g;   /* (Its
                                                **   attitude's steps, as words': hostile -3 ... friendly +1) */
    r = hub_ask (SLOT_WORLD);
    gr = RS_TEST_GRADE (*r);
    r->state = REQ_FREE;
    if (gr == G_BADLY) {
        how = GF_SPURNS;                        /* (An insult: not taken) */
        if (!me) {
            gift_told (GF_SPURNS, kind);
        }
        goto spent;
    }
    if (ct < cs && !(n = lot (n, ct))) {
        how = 0xFE;
        goto spent;                             /* (The store full) */
    }
    if (food) {                                 /* (Food: a meal of it eaten as it's taken, the rest taken by the take
                                                **   rule; its meal's time the receiver's: a ration of it begun, its meals
                                                **   left the receiver's, every eater's (wfeed.c's, one18's) */
        if (item_at (n)->qty > 1) {
            --item_at (n)->qty;
        } else {
            item_at (n)->kind = 0;
        }
        gift_fed (to);                          /* (Its want fed, the ruleset's: one19's) */
    }
    if (item_at (n)->kind) {
        hwho = me;
        hc = to;
        if ((t = handle (HV_HAND, n)) != IR_OK) {   /* (Its hands full and no room, too heavy: the giver's still, its
                                                **   lot whole again) */
            if (c != n) {
                item_at (c)->qty += item_at (n)->qty;
                item_at (n)->kind = 0;
            }
            hub_map (0);
            if (!food) {                        /* (Food: the one eaten eaten still, the rest the giver's) */
                if (!me) {
                    told (t == IR_FULL ? FT_HANDS : FT_HEAVY, kind);
                }
                how = 0xFE;
                goto spent;
            }
        }
    }
    hub_map (0);
    if (food) {
        act_get (aq, AC_EAT);                   /* (The eat row's, the receiver's: the give row's the giver's after) */
        if (me) {
            HUB->actor[k].ready += aq.r.time;
        } else {
            bd.ready += aq.r.time;
        }
        act_get (aq, AC_GIVE);
    }
    if (!me) {
        equip_now ();                           /* (What's to hand now, and its load: the referee's) */
        light_now ();
        den_eq_all = 1;
        den_equip ();                           /* (And the receiver's, body bd) */
        hub_map (0);
        told (food ? FT_ATE : FT_GOT, kind);    /* ("The bandit takes the dagger.", "Grub eats it.") */
    } else {
        t = bk;
        BD_PUT ();
        BD_GET (k);
        den_eq_all = 1;
        den_equip ();                           /* (The receiver's things told the referee) */
        BD_PUT ();
        BD_GET (t);
        den_eq_all = 1;
        den_equip ();                           /* (And the giver's: out of its hands) */
        den_seen (WB_HANDS_TO | (unsigned) kind << 8, to);   /* (Told as it's seen) */
    }
    how = 0;
spent:
    hub_map (0);
    memset (&m, 0, sizeof m);                   /* (The receiver's mind told: taken, or spurned) */
    m.kind = E_FIGHT;
    m.who = me;
    E_FIGHT_DEF (m) = to;
    m.w1 = E_FIGHT_GIFT_W1 ((unsigned char) g, food);
    m.x[3] = gr;                                /* (E_FIGHT:gift's grade) */
    E_FIGHT_SY (m) = bd.y;
    E_FIGHT_SN (m) = bd.sn;
    E_FIGHT_OUT (m) = FO_GIFT;
    m.t = HUB->now;
    if (how != 0xFE) {
        hub_devent (&m);
    }
    if (me) {
        if (how) {
            bd.ready += aq.r.time;              /* (Spurned, or not taken: the offer made, its time; taken, the handing's) */
        }
    } else {
        spend (0, aq.r.time);
    }
    goto done;
none:
    if (!me) {
        hub_map (0);
        if (how != 0xFF) {
            gift_told (how, kind);              /* ("The bandit is out of reach.", "Grub has no use for it.") */
        }
        spend (0, 0);                           /* (No time: free again at once) */
    }
done:
    if (!me) {
        BD_PUT ();                              /* (The receiver, body bd, written back) */
    }
    hub_map (0);
    ++HUB->den_seq;
}

#pragma rodata-name (pop)
#pragma code-name (pop)
