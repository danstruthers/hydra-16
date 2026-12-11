/*
** wtake.c - (dq0w) the take rule, every actor's (Phase 3C's one path, 2026-11-02: DUNGEON.md's one path for every
** actor), and a denizen's own take: its mind's I_TAKE (a its wants, TW_*), the first thing lying in its reach it wants
** taken up by the rule (wfetch.c's errands by it too, an ally's I_FETCH), held, told; none, the nearest it sees told its
** mind (the hub's dig_t).  All of it swapped part take_rule's (../dq0/swap.inc: dq0w.cfg's SW_take_rule), called through its stubs
** (bank.s's: part den_doors's den_more, part errands's den_fetch).
**
** And the things' rest, every actor's by the character's rules (2026-11-04: HOUSE.md's denizens handling things): what it
** holds let fall (I_ROB's I_DROP: the character's let fall, where it stands, no time, a shaft's head takes it), the food
** it holds handed to a fellow beside it (I_PASS: the taker's own hands, as the take rule's; two seconds), a thing thrown
** at the character (I_THROW: things.c's s_throw_at, the character's own: its reach, its bands, the referee's Throwing by
** its sheet; two seconds, as the character's), and what it holds eaten as it's hungry (I_TAKE's TW_FOOD: five minutes,
** as the character's meal; its mind told, the hub's dig_t, TW_ATE).
**
** Only what it's found (the user's, 2026-11-17: one body rule, GAME-CRITIQUE.md's E4): a denizen's own take sees what
** it senses alone, by light or its darkvision, a line clear between, or underfoot, nothing hidden; what's hidden is
** found only by a search of its own (TW_SEARCH: a minute's, its reach, by its sheet, where it sees or feels the place);
** and its reach into a thing respects its compartments as the character's does (the take rule's: a closed one opened, a
** locked one unlocked by its own key or left, a hidden one not found left).
*/

#include <stddef.h>
#include <string.h>
#include <hydra.h>
#include "../dq0/hub.h"
#include "hub0.h"
#include "world.h"
#include "things.h"
#include "outfit.h"
#include "wbody.h"
#include "line.h"
#include "acts.h"

#pragma local-strings (on)
#pragma code-name ("SW_take_rule_CODE")
#pragma rodata-name ("SW_take_rule_RODATA")

unsigned __fastcall__ weight_of (unsigned i);   /* (Part things's) */
unsigned char __fastcall__ throw_at (const char* name);    /* (Part hub_attach's: things.c, every actor's; 0 body bd's, tk_x the thing,
                                                **   iq's x, y and to its mark and how) */
extern struct ireq iq;                          /* (things.c's: the request's copy) */
extern unsigned tk_x, tk_y;
unsigned char __fastcall__ den_things (const struct msg* m);   /* (Part den_errands's: wthings.c, a denizen's things by the
                                                **   character's rules, the act table's rows) */
unsigned __fastcall__ den_room (unsigned n, unsigned did);   /* (Part den_acts's: room on actor did, its hands full: its purse, its pack) */
unsigned char __fastcall__ den_means (unsigned char ac);   /* (Part den_acts's: body bd's means for act row ac, B8) */
unsigned char __fastcall__ s_takes (unsigned n, const struct actor* a);
unsigned char __fastcall__ s_den_grip (unsigned n, const struct actor* a);   /* (Part den_acts's: wthings.c, the hands
                                                **   rule) */
unsigned char __fastcall__ den_got (unsigned i, unsigned char tell);
unsigned __fastcall__ den_tt (unsigned i);      /* (Part den_acts's: a taking's time) */   /* (Part den_acts's: a thing taken, its time, carried, told) */
unsigned char __fastcall__ icomp (unsigned i);  /* (things.c's: thing i's compartment in what holds it, crow its row) */
unsigned char __fastcall__ in_shut (unsigned i);
extern struct comp crow;
unsigned char __fastcall__ ln_seen (unsigned char sn, unsigned x, unsigned y, unsigned tx, unsigned ty,
    unsigned char mode);                        /* (line.s's: the line's, this part's own) */

#define FETCH_HANDS     200                     /* (Quarter pounds: the most a folk denizen lifts in its hands, 50 lb;
                                                **   one without hands, in its mouth, 3 lb: HOUSE.md's fetching) */
#define FETCH_MOUTH     12


/* Told as it's seen (its square in the character's sight: the limbs' news, its kind's) */
static void __fastcall__ news (unsigned w)
{
    unsigned char* p = at (bd.sn, bd.x, bd.y);

    if (p && (*p & T_VIS)) {
        limb_news (w, bk + 1);
    }
    hub_map (0);
}

/* The first thing body bd holds that's food; or (food 0) that's neither a weapon nor a light, nor its takings (a
** robber's, I_LOOT: carried home, 2026-11-23): its number, or 0 */
static unsigned __fastcall__ held (unsigned char food)
{
    unsigned i = 0;
    unsigned char k, y;

    while (bd.did && (i = items (i, IN_DEN, 0)) != 0) {
        if (ip->owner == (unsigned char) bd.did && ip->hide == bd.did >> 8 && (ip->flags & I_HELD) &&
            (food || !(ip->flags & I_LOOT))) {
            k = ip->kind;
            hub_map (KIND_BANK);
            y = !strcmp (CATALOGUE[k].tool, "food");
            if (food ? y : CATALOGUE[k].craft != AP_WEAPON && !CATALOGUE[k].light) {
                hub_map (0);
                return i;
            }
        }
    }
    hub_map (0);
    return 0;
}

/* Thing n let fall where body bd stands (the character's let fall, things.c's put_down_here: no time, a shaft's head takes
** it), told */
static void __fastcall__ let_go (unsigned n)
{
    unsigned char k;

    if (!it_need (bd.sn, (bd.x - STRATUM (bd.sn).x0) >> CW_BITS, (bd.y - STRATUM (bd.sn).y0) >> CW_BITS)) {
        hub_map (0);
        return;
    }
    k = item_at (n)->kind;
    t_down (n, bd.sn, bd.x, bd.y);              /* (At its feet; on a shaft's head it falls: tprim.c's) */
    hub_map (0);
    news (WB_DROP | (unsigned) k << 8);
    ++HUB->den_seq;
}

/* The things' rest: its mind's I_DROP, I_PASS, I_THROW */
static void __fastcall__ rest (const struct msg* m)
{
    struct actq aq;
    unsigned n, mx, my, mt;
    unsigned char k;
    struct msg q2;
    struct item* p;

    if (m->kind == I_DROP) {         /* (Let fall: the drop row's, the character's the same, one9's: none
                                                **   before) */
        for (k = 0; (n = held (0)) != 0; k = 1) {
            let_go (n);
        }
        if (k) {
            act_get (aq, AC_DROP);
            bd.ready += aq.r.time;
        }
    } else if (m->kind == I_PASS) {  /* (Food handed to a fellow beside it: none held, nothing, no time; the
                                                **   one hand of a thing, every actor's, wthings.c's I_HAND: the
                                                **   receiver's take rule, the give row, 2026-11-23); or (t PN_*) a
                                                **   spare weapon or light it needs, wthings.c's to choose */
        n = I_PASS_NEED (*m) ? 0 : held (1);
        if (n || I_PASS_NEED (*m)) {
            memcpy (&q2, m, sizeof q2);
            q2.kind = I_HAND;
            I_HAND_NEED (q2) = I_PASS_NEED (*m);
            I_HAND_THING (q2) = n;
            I_HAND_TO (q2) = I_PASS_FELLOW (*m);
            den_things (&q2);
        }
    } else {                                    /* (I_THROW: its own, in hand or not, at the square its mind chose (x, y),
                                                **   thrown hard if it said so (how MN_HARD): the character's throw, its line
                                                **   walked, the throw row's time, every actor's, one17's) */
        p = item_at (I_THROW_THING (*m));
        n = p->where == IW_DEN && p->owner == (unsigned char) bd.did && p->hide == bd.did >> 8;
        hub_map (0);
        if (n) {
            tk_x = I_THROW_THING (*m);
            act_get (aq, AC_THROW);
            bd.ready += aq.r.time;
            mx = iq.x;                          /* (The character's request kept: the mark its, the actor's put in) */
            my = iq.y;
            mt = iq.to;
            iq.x = I_THROW_X (*m);
            iq.y = I_THROW_Y (*m);
            iq.to = I_THROW_HOW (*m);
            throw_at (0);                       /* (Told there, as it's seen, before what it strikes on its way) */
            iq.x = mx;
            iq.y = my;
            iq.to = mt;
            hub_map (0);
            ++HUB->den_seq;
        }
    }
}

/* The take rule, every actor's (Phase 3C's one path, DUNGEON.md's: the character's own, things.c's get, the same
** tests, its pack and hands after): thing n taken up by body bd: lying on a square (or on what lies there) its own or
** beside it, IR_NOT_HERE else; a portal's part, IR_FIXED; fixed where it stands (a theme's altar), IR_NO; and a
** denizen's own: more than it lifts (in its hands, a folk's, 50 lb; in its mouth, 3 lb: HOUSE.md's), IR_HEAVY; its
** hands full (two things held), IR_FULL; in a thing, reached into by its compartments' rules (Ac5's way, wfight.c's way_open: a hidden one
** the character hasn't found none of its, a closed one not: IR_NOT_HERE, one it can't get to; the user's, 2026-11-17);
** else IR_OK.  The square it lies on in tk_x, tk_y */
unsigned tk_x, tk_y;
#pragma code-name (push, "SW_sconces_CODE")      /* (Part sconces's, as the packer had it: part take_rule's room,
                                                **   one12's) */
#pragma rodata-name (push, "SW_sconces_RODATA")
unsigned char __fastcall__ s_take_rule (unsigned n)
{
    struct item* p;
    unsigned c;
    unsigned char k, h;

    h = item_at (n)->where == IW_ITEM ? item_at (item_at (n)->x)->kind : 0;   /* (What it's in: a body's, a worn kind stripped) */
    for (c = n; (p = item_at (c))->where == IW_ITEM; c = p->x) {
    }
    tk_x = p->x;
    tk_y = p->y;
    k = item_at (n)->kind;
    if (!k || p->where != IW_SQUARE || p->sn != bd.sn || (unsigned) (tk_x - bd.x + 1) > 2 ||
        (unsigned) (tk_y - bd.y + 1) > 2 || ((tk_x != bd.x || tk_y != bd.y) && TILE (*at (bd.sn, tk_x, tk_y)) == T_PIT)) {
        k = IR_NOT_HERE;                        /* (Down in a pit, from its edge: the character's own rule, H10) */
    } else if (item_at (n)->where == IW_PORTAL) {
        k = IR_FIXED;
    } else if (hub_map (KIND_BANK), CATALOGUE[k].keeps & KF_FIXED) {
        k = IR_NO;
    } else if ((h == KI_BODY || h == KI_BONES) && (CATALOGUE[k].flags & K_WEAR) && !den_means (AC_STRIP)) {
        k = IR_HEAVY;                           /* (A worn kind stripped from a body: the strip row's hands, B8's) */
    } else if ((k = s_takes (n, &bd)) == IR_OK && item_at (n)->where == IW_ITEM &&
        way_open (item_at (n)->x, bk + 1 | icomp (n) << 4 | WAY_PLAN) == WAY_NO) {
        k = IR_NOT_HERE;                        /* (In one locked at any level on the way, its key not carried: no way
                                                **   to it, Ac5's, wfight.c's way_open; closed ones opened on the way,
                                                **   part handle's) */
    }
    hub_map (0);
    return k;
}
#pragma rodata-name (pop)
#pragma code-name (pop)

/* Whether actor a (a copy, or bd) takes thing n into its hands, or onto it (the receiver's take rule, every taking's, a
** thing taken up, handed over, a gift's: one-path.md's step 4, one8's, 2026-11-28; wthings.c's hand its copy before,
** a gift none): more than it lifts (in its hands, a folk's, 50 lb; in its mouth, 3 lb: HOUSE.md's), IR_HEAVY; its hands
** full (two things held; a mouth one) and no room on it (its purse for coins, its pack), IR_FULL; else IR_OK.  Part
** den_acts's (part take_rule's room, one9's: its hands and its room there) */
#pragma code-name (push, "SW_den_acts_CODE")
#pragma rodata-name (push, "SW_den_acts_RODATA")
unsigned char __fastcall__ s_takes (unsigned n, const struct actor* a)
{
    return weight_of (n) > (a->body == BD_TWO ? FETCH_HANDS : FETCH_MOUTH) ? IR_HEAVY : !s_den_grip (n, a) &&
        !den_room (n, a->did) ? IR_FULL : IR_OK;
}
#pragma code-name (pop)
#pragma rodata-name (pop)

/* ---- Only what it's found (the user's, 2026-11-17) */
static unsigned char want, dark, cleared;       /* (The take's: its wants, its darkvision, got's) */
static unsigned armw;                           /* (The worth of the best armour it wears: TW_ARMOUR's, 2026-11-23) */

/* Whether body bd wears a thing of kind k, or (k 0) the worth of the best armour it wears (armw) */
static unsigned char __fastcall__ worn_k (unsigned char k)
{
    unsigned i = 0;
    unsigned char j;

    armw = k ? armw : 0;
    while ((i = items (i, IN_DEN, 0)) != 0) {
        if (ip->owner == (unsigned char) bd.did && ip->hide == bd.did >> 8 && (ip->flags & I_WORN)) {
            if ((j = ip->kind) == k) {
                hub_map (0);
                return 1;
            }
            hub_map (KIND_BANK);
            if (!k && CATALOGUE[j].craft == AP_ARMOUR && CATALOGUE[j].value > armw) {
                armw = CATALOGUE[j].value;
            }
        }
    }
    hub_map (0);
    return 0;
}

/* The thing ip (items ()'s) at body bd's own home, its lair's own or its takings: 1 (left there) */
static unsigned char home_near (void)
{
    return ip->sn == bd.hsn && (unsigned) (ip->x - bd.hx + 1) <= 2 && (unsigned) (ip->y - bd.hy + 1) <= 2;
}

/* Square x, y, d squares off body bd (the more of across and down, its four at most), as it senses it: underfoot, felt
** where it stands; else lit (a room's light, the character's: unlit_at's) or within its darkvision, a line clear
** between (the eye's, line.h's: no rock, wall, shut door), as its eyes stand (its position's): 1 sensed */
static unsigned char __fastcall__ sensed (unsigned x, unsigned y, unsigned char d)
{
    if (!d) {
        return 1;
    }
    if (d > dark && unlit_at (bd.sn, x, y)) {
        return 0;
    }
    ln_eye = LN_EYES (bd.pos);
    return !ln_seen (bd.sn, bd.x, bd.y, x, y, LN_SIGHT);
}

/* Thing i, in another, as body bd sees it lying: what it's in open all the way out (no lid down, no tie tied, no
** hidden compartment: it's found only what it's found, the user's, 2026-11-17), lying on a square at the last (not
** another's, not the character's); that record in ip (items ()'s: its square, for the look's tests), else 0.  A thing
** in a container within reach to hand at any depth (the user's H17, 2026-11-21, every actor's) */
static unsigned char __fastcall__ open_out (unsigned i)
{
    unsigned char c;

    for (;;) {
        ip = item_at (i);
        if (ip->where != IW_ITEM) {
            return ip->where == IW_SQUARE;
        }
        c = icomp (i);                          /* (Its compartment, crow its row) */
        if (c && (crow.noun & CC_HIDDEN)) {
            return 0;
        }
        i = item_at (i)->x;
        if (item_at (i)->shut & IS_SHUT_C (c)) {
            return 0;
        }
    }
}

/* Kind k as body bd wants it (want's): a weapon in hand, its having none (the catalogue's weapons held in a hand, not
** a lot counted); food; coins and jewels; armour better than it wears (TW_ARMOUR, the user's, 2026-11-23: a kind it
** doesn't wear, worth more than the best it does, armw): its craft (AP_*) plus 1, or 0 */
static unsigned char __fastcall__ wanted (unsigned char k)
{
    unsigned char c, f, r;

    hub_map (KIND_BANK);
    c = CATALOGUE[k].craft;
    f = CATALOGUE[k].flags;
    r = ((want & TW_ARMS) && c == AP_WEAPON && (f & K_HAND) && !(CATALOGUE[k].form & KF_COUNT)) ||
        ((want & TW_FOOD) && !strcmp (CATALOGUE[k].tool, "food")) ||
        ((want & TW_LOOT) && (k == KI_PENNIES || k == KI_CROWNS || k == KI_FARTHINGS || c == AP_JEWEL));
    if (!r && (want & TW_ARMOUR) && c == AP_ARMOUR && (f & K_WEAR) && CATALOGUE[k].value > armw) {
        r = !worn_k (k);
    }
    return r ? c + 1 : 0;
}

/* Thing i (its kind k, its craft c plus 1: wanted's) taken up by body bd by the take rule, held (its own: a weapon told
** the referee, its hand's), told (E_BEAT WB_PICKS: "The bandit snatches up its sword."): 1; or 0 (cleared 1: a weapon
** wanted, its hands full of other things, a hand made free by B5's rule as the character's busy hands' are (part
** den_acts's den_free: put home, slung), and still not taken) */
static unsigned char __fastcall__ got (unsigned i, unsigned char k, unsigned char c)
{
    unsigned char f, w = c == AP_WEAPON + 1;
    unsigned s, a;

    cleared = w && !den_grip (i, &bd);
    if ((f = s_take_rule (i)) != IR_OK || (w && !den_free (i, 0))) {   /* (A weapon wanted in hand, its hands full of
                                                **   other things: a hand made free by B5's rule, the one rule's, not
                                                **   let fall, one12's) */
        return 0;
    }
    if (w) {
        for (s = i; item_at (s)->where == IW_ITEM && !in_shut (s); s = item_at (s)->x) {
        }
        if ((s = item_at (s)->where == IW_ITEM ? item_at (i)->x : 0) != 0 &&
            (a = way_open (s, bk + 1 | icomp (i) << 4)) == WAY_NO) {
            return 0;                           /* (Out of a thing closed at any level: its way, Ac5's, every
                                                **   taking's, one10's: den_tt's time alone before) */
        }
        bd.ready += den_tt (i);                 /* (Two seconds: stooped, taken up, the take row's; out of a thing the
                                                **   takeout row's and its levels: wthings.c's, every taking's) */
        if (i != (bd.dropped & ~DR_OWN) || !bd.arm) {   /* (A weapon: in its hand as its own let fall is */
            bd.dropped = i | DR_OWN;            /*   taken up again, part den_things's den_took; that one, */
            bd.arm = k;                         /*   as it is) */
        }
        den_took ();
        if (s) {
            way_close (s, a | WAY_DONE);
        }
    } else {
        den_got (i, 1);                         /* (Its time, the take's or the takeout's and its reach; carried by
                                                **   the character's rule, coins its purse, a hand, else its pack;
                                                **   told: wthings.c's, 2026-11-23) */
        den_saw = 1;
    }
    hub_map (0);
    ++HUB->den_seq;
    if (bd.doing != DO_DIG) {
        HUB->dig_t[bk] = w ? 0 : TW_GOT;        /* (Its mind's to see to it: worn, put away, 2026-11-23; a weapon in
                                                **   hand, nothing: no thing seen told it still, the one it took
                                                **   perhaps, aim's) */
    }
    return 1;
}

/* Body bd's own take (its mind's I_TAKE, Phase 3C's one path: a its wants, TW_*): the first thing lying within its
** reach it wants (wanted's), by the take rule, got (held, told); none, the nearest one lying within four squares told
** its mind (the hub's dig_t, TW_SEEN | its offsets from the square it asked from, which the mind keeps: it goes to the
** thing's square, and asks again beside it).  Only what it senses (the user's,
** 2026-11-17): nothing hidden, a thing's square sensed (sensed's: by light or its darkvision, I_TAKE's b, a line clear
** between; or underfoot).  Its own search first, if it's asked (TW_SEARCH: a robber where it last sensed the
** character): the character's search about it, wsearch.c's (a minute's, by its sheet, where it sees or feels the
** place: the hidden doors, traps, things and ones hiding in its reach; what it finds uncovered), then its take as ever */
void __fastcall__ s_den_take (const struct msg* m)
{
    struct msg e;                               /* (On the C stack: its meal's intent, part feed's) */
    unsigned i, seen = 0;
    unsigned char k, f, c, d, best = 5, folk;
    int dx, dy;

    if (m->kind != I_TAKE) {
        rest (m);                               /* (The things' rest: above) */
        return;
    }
    want = I_TAKE_WANT (*m);
    dark = I_TAKE_DARK (*m);
    if (want & TW_ARMOUR) {
        worn_k (0);                             /* (The best it wears, armour's: what's better) */
    }
    if (want & TW_SEARCH) {                     /* (Its own search first, a robber's where it lost the character: the
                                                **   character's own, every actor's, wsearch.c's (the one-path plan's
                                                **   stage 2, 2026-11-21): what it finds uncovered, taken as anything
                                                **   lying is, below) */
        den_search (dark);
    }
    if ((want & TW_FOOD) && (i = held (1)) != 0) {   /* (Hungry, with food in hand: a meal of it, every eater's (part
                                                **   feed's, one18's: the eat row's time, its want fed by the act); its
                                                **   take told it's done so) */
        memset (&e, 0, sizeof e);
        e.kind = I_EAT;
        e.who = bk + 1;
        I_EAT_THING (e) = i;
        feed_act (&e);
        hub_map (0);
        HUB->dig_t[bk] = TW_ATE;
        return;
    }

    hub_map (0);
    folk = HUB->folk[bk];                       /* (A beast's food meat: a carcass lying, its meals in it, eaten where it
                                                **   lies, a kill's or any (B9's, the user's, 2026-12-03 and 2026-12-04:
                                                **   "A beast eats it all the same"), nothing taken up: one19b's) */
    for (i = 0; (i = items (i, IN_SQUARE | IN_ITEM, 0)) != 0; ) {
        if (!folk) {
            if (ip->kind != KI_BODY || !ip->fuel || ip->where != IW_SQUARE || (ip->flags & I_HIDDEN) || !(want & TW_FOOD)) {
                continue;
            }
            c = 0;
        } else if ((ip->flags & I_HIDDEN) || !(c = wanted (k = ip->kind)) || !open_out (i)) {
            continue;                           /* (Hidden: its search's alone; not wanted; in a thing that's shut, or
                                                **   not lying about: a thing in an open one seen in it, at any depth,
                                                **   the one-path plan's stage 2, 2026-11-23, the user's H17; ip what
                                                **   it's in at the last) */
        }
        if (ip->sn != bd.sn || (unsigned) ((dx = ip->x - bd.x) + 4) > 8 || (unsigned) ((dy = ip->y - bd.y) + 4) > 8 ||
            (folk && home_near ())) {
            continue;                           /* (Out of its sight's four squares; at its own home, its lair's own
                                                **   or its takings, left there; a beast's meat anywhere) */
        }
        d = dx < 0 ? -dx : dx;
        f = dy < 0 ? -dy : dy;
        d = d > f ? d : f;
        if (!sensed (bd.x + dx, bd.y + dy, d)) {
            continue;                           /* (Unseen: in the dark, beyond a wall, a shut door) */
        }
        if (d > 1) {
            if (d < best) {                     /* (Out of its reach: the nearest, told its mind, its offsets from
                                                **   where it asked from: the mind keeps that square, aim's) */
                best = d;
                seen = TW_SEEN | (dx + 8) | (dy + 8) << 4;
            }
            continue;
        }
        if (!folk) {
            memset (&e, 0, sizeof e);           /* (Meat in its reach: eaten where it lies, a meal, the world's act (part
                                                **   feed's), its take told it's done so) */
            e.kind = I_EAT;
            e.who = bk + 1;
            I_EAT_THING (e) = i;
            feed_act (&e);
            hub_map (0);
            HUB->dig_t[bk] = TW_ATE;
            return;
        }
        if (got (i, k, c)) {
            return;
        }
        if (cleared) {
            seen = 0;
        }
    }
    hub_map (0);
    if (bd.doing != DO_DIG) {
        HUB->dig_t[bk] = seen;                  /* (Nothing done, no time: what it saw, or none, told its mind; a
                                                **   tunneller's dig_t its spell's) */
    }
}
