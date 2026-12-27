/*
** wfeed.c - (dq0w, swapped part feed: ../dq0/swap.inc) eating and drinking, every eater's (one18's, the one-path rewrite's
** step 10: one-path.md's 1.5; HOUSE.md's water, hunger and thirst): the character's "eat" and "drink" its intent (I_ROB
** I_EAT, I_DRINK: feed.c's, the UI's words and its mind's choice, its reach's steps), an actor's its mind's, each by one
** rule here.  A meal is a third of a ration (the character's measure, HOUSE.md's: eight hours of hunger off, the referee's
** WANT_MEAL), eaten from food the eater carries (the thing named, else the world's choice: a lot begun first, then one in
** hand), or an actor's at its lair's larder (food lying in its lair's home room, its stores: the larder used up as any
** food is, T3; a closed sack opened on the way and closed after, Ac5); a lot's first ration begun keeps its meals eaten
** (the lot's fuel, MEAL_RATION a ration), the ration used up at its last.  A pint (six hours of thirst off) is drunk where
** the drinker stands in water, or at a well beside it (as many as it wants: the source runs on), else from water it
** carries (a pint of a lot used up each), or an actor's at its lair's water (its home room's cask); still water foul,
** the flux's (the character's told the referee, an actor's its exposure, daff: the referee's to judge, B4).  Each meal
** the eat row's time, each pint the drink row's (Ti1).  The eater's want kept by its keeper, fed by the act: the
** character's and an actor's alike the referee's (RS_TIME: the meals, the pints, foul; one19's, B9: every body's want
** the ruleset's, the minds reading it).  Told as every eater's (E_BEAT WB_EATS, WB_DRINKS: "You eat a meal.", "The bandit eats
** a meal.": the character's own, an actor's as it's seen); the character's refused told (E_TASK TE_FED), an actor's
** nothing.  Whether to eat or drink, and how much, is the eater's mind's (Ac4: the character's not hungry, its vow of
** fasting, the UI's; an actor's its mind's want).
*/

#include <stddef.h>
#include <string.h>
#include <hydra.h>
#include "../dq0/hub.h"
#include "hub0.h"
#include "../dq0/rs.h"
#include "world.h"
#include "things.h"
#include "wbody.h"
#include "acts.h"
#include "tprim.h"

#pragma local-strings (on)
#pragma code-name ("SW_feed_CODE")
#pragma rodata-name ("SW_feed_RODATA")

unsigned char __fastcall__ icomp (unsigned i);  /* (things.c's: thing i's compartment in what holds it) */
unsigned char __fastcall__ in_shut (unsigned i);
unsigned char __fastcall__ use_up (unsigned n, unsigned char by);  /* (Part portals's stub) */
unsigned char __fastcall__ den_means (unsigned char ac);   /* (Part den_acts's: body bd's means for act row ac, B8) */
unsigned char __fastcall__ tend_act (const struct msg* q);  /* (Part aid's: waid.c, one18b's) */

#define WATER_KEY(k)    (!strcmp (CATALOGUE[k].tool, "water"))
#define FOOD_KEY(k)     (!strcmp (CATALOGUE[k].tool, "food"))

#define me              ((unsigned char) (bk + 1))   /* (The eater: 0 the character (bk 0xFF meanwhile), else body bd's entry
                                                **   plus 1: no byte of the main RAM's) */

/* Thing i where the eater can eat or drink from it: carried (1, the character's or body bd's own however deep), or (an
** actor at home in its lair's home room, home; else 0xFF) lying there, nobody's, however deep (2); else 0 */
static unsigned char __fastcall__ to_hand (unsigned i, unsigned char home)
{
    unsigned s;

    if (t_holder (i) == TO_KEY (me)) {
        return 1;
    }
    if (home == 0xFF || t_holder (i) != T_NONE) {
        return 0;
    }
    for (s = i; item_at (s)->where == IW_ITEM; s = item_at (s)->x) {
    }
    return item_at (s)->where == IW_SQUARE && item_at (s)->sn == bd.sn && room_of (bd.sn, item_at (s)->x,
        item_at (s)->y) == home ? 2 : 0;
}

/* The food or the water (water 1) the eater would take from: the thing named (t, if it's to hand and of its key), else
** the first to hand: at its lair's home, what lies there (its larder), then one in hand, then one carried: its number,
** or 0 */
static unsigned __fastcall__ what_of (unsigned t, unsigned char water)
{
    unsigned i = 0, best = 0;
    unsigned char k, s, bs = 0, h, home;

    hub_map (0);
    home = me && bd.sn == bd.hsn && (h = room_of (bd.sn, bd.hx, bd.hy)) != 0xFF && room_of (bd.sn, bd.x, bd.y) == h ? h :
        0xFF;                                   /* (Its lair's home room, an actor at home there: its stores) */
    while ((i = items (i, IN_ACTOR | IN_DEN | IN_ITEM | IN_SQUARE, 0)) != 0) {
        if (t && i != t) {
            continue;
        }
        k = ip->kind;
        s = ip->flags & I_HELD ? 2 : 0;
        hub_map (KIND_BANK);
        if ((water ? WATER_KEY (k) : FOOD_KEY (k)) && (h = to_hand (i, home)) != 0) {
            s |= h == 2 ? 4 : 0;                /* (At its lair's larder, its stores before what it carries: "Folk eat
                                                **   three meals a day at their lair's larder, from it; with none there,
                                                **   they eat what they carry", Ac4's Hungry, one19's) */
            if (!best || s > bs) {
                best = i;
                bs = s;
            }
        }
    }
    hub_map (0);
    return best;
}

/* Its way to thing i opened (Ac5: one in a closed sack, the larder's, its own pack's), the handling's after (s the thing
** it's in, 0 none): the way's levels for way_close, or WAY_NO.  An actor's: the character's got out first by its reach's
** steps (the UI's, its catalogue code's: in hand), none here */
static unsigned __fastcall__ way_to (unsigned i, unsigned* s)
{
    unsigned c;

    *s = 0;
    if (!me) {
        return 0;
    }
    for (c = i; item_at (c)->where == IW_ITEM && !in_shut (c); c = item_at (c)->x) {
    }
    if (item_at (c)->where != IW_ITEM) {
        return 0;
    }
    *s = item_at (i)->x;
    return way_open (*s, me | icomp (i) << 4);
}

/* One of lot n used up (a ration at its last meal, a pint): the character's by the things' one way (its last told,
** "That was the last of your rations."), an actor's quietly (its meal told as it's seen) */
static void __fastcall__ one_gone (unsigned n)
{
    if (!me) {
        use_up (n, 0);
        ix_make ();                             /* (What it carries, the UI's first words': as the things' IO_USE did) */
    } else if (item_at (n)->qty > 1) {
        --item_at (n)->qty;
    } else {
        item_at (n)->kind = 0;
    }
    hub_map (0);
}

/* The eater's want fed, every eater's by the ruleset (one19's: WORLD-MODEL.md's B9, the referee's, the character's and an
** actor's alike): RS_TIME, no minutes, its meals (| 0x80 a ration begun) and pints (| 0x80 foul: the character's flux
** the referee's to judge with it; an actor's its exposure, daff, told with the bodies' time), other the eater; the
** reply the actors' want, put where the minds read it, an actor eater's meals left where the world reads them (dmeal);
** the character eater's its want, its meals left among it (step 12's: its referee's own, the UI bank's pcwant, dmeal[0]) */
static void __fastcall__ fed (unsigned char meals, unsigned char pints, unsigned char foul)
{
    struct req* r;
    unsigned char e, lv;

    hub_map (0);
    if (me && foul) {
        daff[me] = TB (AK_FLUX, 1, 0);          /* (Still water drunk: exposed, told the referee with the bodies' time) */
        foul = 0;
    }
    r = &HUB->slot[SLOT_WORLD];
    r->kind = RS_TIME;
    r->actor = 0;
    r->other = me;
    r->a = r->b = 0;
    RS_TIME_MINUTES (*r) = RS_TIME_BLEEDERS (*r) = 0;
    RS_TIME_DROWNED (*r) = 0;
    RS_TIME_MEAL (*r) = meals;                  /* (| 0x80 a ration begun: the referee's count of its meals, the
                                                **   character's its want's, an actor's its sheet's) */
    RS_TIME_DRINK (*r) = pints | foul;
    WANT_LIVE (r, lv);
    r = hub_ask (SLOT_WORLD);
    r->state = REQ_FREE;
    if (!me) {
        WANT_PC (r);
    } else {
        e = RS_TIME_LEFT (*r);
        WANT_PUT (r, lv);
        hub_map (UI_BANK);
        UIREC->dmeal[me] = e;
    }
    hub_map (0);
}

/* Thing t a carcass with meat in it (items.h's: KI_BODY, its meals its fuel) lying where the eater stands or beside it,
** eaten where it lies (B9, the user's of 2026-12-03, one19b's): 1, else 0 */
static unsigned char __fastcall__ carcass (unsigned t)
{
    const struct item* p;
    unsigned x = bd.x, y = bd.y;
    unsigned char sn = bd.sn;

    hub_map (0);
    if (!me) {
        x = HUB->pc.x;
        y = HUB->pc.y;
        sn = HUB->pc.sn;
    }
    p = item_at (t);
    return p->kind == KI_BODY && p->fuel && p->where == IW_SQUARE && p->sn == sn && (unsigned) (p->x - x + 1) <= 2 &&
        (unsigned) (p->y - y + 1) <= 2;
}

/* Told: the character's own, an actor's as it's seen (the limbs' news, E_BEAT: WB_EATS, WB_DRINKS, the vessel's kind) */
static void __fastcall__ seen (unsigned w)
{
    unsigned char* p;

    if (me) {
        p = at (bd.sn, bd.x, bd.y);
        if (!p || !(*p & T_VIS)) {
            return;
        }
    }
    limb_news (w, me);
}

/* Eating and drinking (I_EAT, I_DRINK: q its intent), by the eater q->who: 0 the character (its intent the UI's:
** feed.c's), else body bd (its mind's); a wound bound (I_TEND; q 0 the character's plan, IO_TREAT's), tend's: its
** result */
unsigned char __fastcall__ s_feed_act (const struct msg* q)
{
    struct actq aq;
    unsigned n, s, w;
    unsigned char p = 0, want, foul = 0, k, d, kb = bk;

    if (!q || !q->who) {
        bk = 0xFF;                              /* (The character's: me 0) */
    }
    if (!q || q->kind == I_TEND) {
        p = tend_act (q);                       /* (A wound bound: part aid's, waid.c, one18b's) */
        bk = kb;
        hub_map (0);
        ++HUB->den_seq;
        return p;
    }
    want = I_EAT_PINTS (*q) & ~FD_VESSEL;
    if (!want) {
        want = 1;
    }
    if (q->kind == I_EAT) {          /* (Its meals, each a third of a ration: one begun used up first, as the
                                                **   character's always was, its meals left the eater's) */
        act_get (aq, AC_EAT);
        if ((n = I_EAT_THING (*q)) != 0 && carcass (n)) {
            hub_map (0);
            w = ((unsigned*) &HUB->now)[1];     /* (A carcass's meat, eaten where it lies, its wanted meals or what's
                                                **   left; rotten, its eater sickened: the existing exposure, spoiled
                                                **   food's, the referee's to judge, B4 ("rotten meat sickens whoever eats
                                                **   it", the user's, 2026-12-04: whose mind eats it is its own, a beast's
                                                **   all the same, folk's never: one19b's)) */
            p = item_at (n)->fuel < want ? item_at (n)->fuel : want;
            item_at (n)->fuel -= p;
            w -= BODY_DIED (item_at (n));
            foul = (w >> 8) || (unsigned char) w >= ROT_OF (item_at (n));
            hub_map (0);
            if (foul) {
                daff[me] = TB (AK_FOOD, 1, 0);  /* (Every eater's, told the referee with the bodies' time) */
            }
            spend (me, (unsigned long) aq.r.time * p);
            seen (WB_EATS);
            fed (p, 0, 0);
            goto done;
        }
        hub_map (UI_BANK);
        d = UIREC->dmeal[me];                   /* (The eater's rations begun, every eater's (the character's [0], its
                                                **   want's, step 12's): the referee's, put in the UI bank as it
                                                **   tells them, one19's) */
        foul = 0;
        while (p < want) {
            if (!d) {
                if ((n = what_of (I_EAT_THING (*q), 0)) == 0 || (w = way_to (n, &s)) == WAY_NO) {
                    break;
                }
                one_gone (n);                   /* (A ration begun: used up, its meals the eater's) */
                if (s) {
                    way_close (s, w | WAY_DONE);
                }
                d = MEAL_RATION;
                foul = 0x80;                    /* (The referee's: a day's ration begun, RS_TIME_RATION) */
            }
            --d;
            ++p;
        }
        if (!p) {
            if (!me) {
                hub_map (0);
                evb = FD_NOFOOD;
                event (E_TASK, 0, TE_FED);
                spend (0, 0);                   /* (Refused: no time, free again at once) */
            }
            goto done;
        }
        hub_map (0);
        spend (me, (unsigned long) aq.r.time * p);
        seen (WB_EATS);
        fed (p | foul, 0, 0);
        goto done;
    }
    act_get (aq, AC_DRINK);
    k = 0;
    d = 0;
    if (!(I_DRINK_PINTS (*q) & FD_VESSEL)) {
        hub_map (0);
        d = me ? water_at (WA_BODY) : WET0 ();  /* (Water where it stands, its depth | WET_RUNS: the character's the
                                                **   world's dwater[0]) */
        foul = (unsigned char) (d - 1) < 0x7F ? 0x80 : 0;   /* (Still: foul, the referee's flux, 2026-10-31) */
        if (!d) {
            d = water_at (me ? WA_BODY | 1 : 1);    /* (A well beside it) */
        }
    }
    if (d) {
        p = want;                               /* (Its fill where it stands, or at a well: the source runs on) */
    } else {
        while (p < want && (n = what_of (0, 1)) != 0) {
            w = item_at (n)->where == IW_ITEM ? item_at (n)->x : n;   /* (Its vessel, drunk from: its stopper the drink's,
                                                **   its way out of what it's in Ac5's) */
            k = item_at (w)->kind;              /* (Told by its vessel: "from your waterskin") */
            if ((me && !den_means (AC_DRINK)) || (w = way_to (w, &s)) == WAY_NO) {
                break;                          /* (A vessel wants a hand to drink from: a beast's mouth none, B8) */
            }
            foul |= item_at (n)->wear ? 0x80 : 0;   /* (Filled from still water: the flux's risk, as drunk there) */
            one_gone (n);
            if (s) {
                way_close (s, w | WAY_DONE);
            }
            ++p;
        }
        if (!p) {
            if (!me) {
                hub_map (0);
                evb = FD_NODRINK;
                event (E_TASK, 0, TE_FED);
                spend (0, 0);
            }
            goto done;
        }
        if (!k) {
            k = KI_WATER;
        }
    }
    hub_map (0);
    spend (me, (unsigned long) aq.r.time * p);
    seen (WB_DRINKS | (unsigned) k << 8);
    fed (0, p, foul);
done:
    bk = kb;
    hub_map (0);
    ++HUB->den_seq;
    return 0;
}
